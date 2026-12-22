// gpu.h on wgpu-native (v29), whose library is opened at run time: a package can't ship a prebuilt
// library, so nothing is linked at build time.
#include "gpu.h"

#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "include/webgpu/wgpu.h"

#define FUNCTIONS(X) \
  X(CreateInstance) X(InstanceRequestAdapter) X(AdapterRequestDevice) X(AdapterGetInfo) \
  X(AdapterInfoFreeMembers) X(DeviceGetQueue) X(DeviceCreateBuffer) X(QueueWriteBuffer) \
  X(BufferMapAsync) X(BufferGetConstMappedRange) X(BufferUnmap) X(BufferRelease) X(BufferDestroy) \
  X(DeviceCreateTexture) X(TextureCreateView) X(QueueWriteTexture) X(TextureRelease) X(TextureDestroy) \
  X(TextureViewRelease) X(DeviceCreateSampler) X(SamplerRelease) X(DeviceCreateShaderModule) \
  X(ShaderModuleRelease) X(DeviceCreateRenderPipeline) X(RenderPipelineRelease) \
  X(RenderPipelineGetBindGroupLayout) X(DeviceCreateComputePipeline) X(ComputePipelineRelease) \
  X(ComputePipelineGetBindGroupLayout) X(BindGroupLayoutRelease) X(DeviceCreateBindGroup) \
  X(BindGroupRelease) X(InstanceCreateSurface) X(SurfaceConfigure) X(SurfaceGetCurrentTexture) \
  X(SurfacePresent) X(SurfaceRelease) X(DeviceCreateCommandEncoder) X(CommandEncoderBeginRenderPass) \
  X(CommandEncoderBeginComputePass) X(CommandEncoderCopyTextureToTexture) \
  X(CommandEncoderCopyTextureToBuffer) X(CommandEncoderCopyBufferToBuffer) X(CommandEncoderFinish) \
  X(CommandEncoderRelease) X(CommandBufferRelease) X(QueueSubmit) X(RenderPassEncoderSetPipeline) \
  X(RenderPassEncoderSetBindGroup) X(RenderPassEncoderSetScissorRect) X(RenderPassEncoderSetIndexBuffer) \
  X(RenderPassEncoderDraw) X(RenderPassEncoderDrawIndexed) X(RenderPassEncoderEnd) \
  X(RenderPassEncoderRelease) X(ComputePassEncoderSetPipeline) X(ComputePassEncoderSetBindGroup) \
  X(ComputePassEncoderDispatchWorkgroups) X(ComputePassEncoderEnd) X(ComputePassEncoderRelease)

static struct {
#define FIELD(name) WGPUProc##name name;
  FUNCTIONS(FIELD)
#undef FIELD
  WGPUBool (*DevicePoll)(WGPUDevice, WGPUBool, const WGPUSubmissionIndex *);
} w;

struct vgpu_buffer { WGPUBuffer buffer; uint64_t size; };
struct vgpu_texture { WGPUTexture texture; WGPUTextureView view; int32_t width, height, format; int owned; };
struct vgpu_sampler { WGPUSampler sampler; };
struct vgpu_shader { WGPUShaderModule module; };
struct vgpu_pipeline { WGPURenderPipeline render; WGPUComputePipeline compute; };
struct vgpu_bindings { WGPUBindGroup group; };
struct vgpu_surface { WGPUSurface surface; vgpu_texture frame; };

static WGPUInstance instance;
static WGPUAdapter adapter;
static WGPUDevice device;
static WGPUQueue queue;
static WGPUCommandEncoder encoder;
static WGPURenderPassEncoder pass;
static WGPUComputePassEncoder compute;
static char error[2048];
static char adapter_name[256];
static int64_t errors;

static void fail(const char *what, WGPUStringView why) {
  size_t n = why.data ? (why.length == WGPU_STRLEN ? strlen(why.data) : why.length) : 0;
  snprintf(error, sizeof error, "%s%s%.*s", what, n ? ": " : "", (int)n, n ? why.data : "");
}
static void fail_text(const char *what, const char *why) {
  fail(what, (WGPUStringView){why, why ? strlen(why) : 0});
}
static WGPUStringView view(const char *s) { return (WGPUStringView){s, WGPU_STRLEN}; }

static void on_error(WGPUDevice const *d, WGPUErrorType type, WGPUStringView message, void *a, void *b) {
  (void)d; (void)type; (void)a; (void)b;
  errors++;
  fail("gpu", message);
}
static void on_adapter(WGPURequestAdapterStatus status, WGPUAdapter got, WGPUStringView message, void *a, void *b) {
  (void)a; (void)b;
  if (status == WGPURequestAdapterStatus_Success) adapter = got;
  else fail("no GPU adapter", message);
}
static void on_device(WGPURequestDeviceStatus status, WGPUDevice got, WGPUStringView message, void *a, void *b) {
  (void)a; (void)b;
  if (status == WGPURequestDeviceStatus_Success) device = got;
  else fail("no GPU device", message);
}

int32_t vgpu_open(const char *library) {
  if (device) return 0;
  void *lib = NULL;
  if (library[0]) {
    lib = dlopen(library, RTLD_NOW | RTLD_LOCAL);
  } else {
    // Beside the program, or in its bundle.
    static const char *const places[] = {"@executable_path/libwgpu_native.dylib",
                                         "@executable_path/../Frameworks/libwgpu_native.dylib"};
    for (size_t i = 0; !lib && i < sizeof places / sizeof *places; i++) {
      lib = dlopen(places[i], RTLD_NOW | RTLD_LOCAL);
    }
  }
  if (!lib) {
    fail_text("cannot load wgpu-native", dlerror());
    return 1;
  }
#define LOAD(name)                                          \
  if (!(w.name = (WGPUProc##name)dlsym(lib, "wgpu" #name))) { \
    fail_text("wgpu-native has no function", "wgpu" #name);   \
    return 1;                                               \
  }
  FUNCTIONS(LOAD)
#undef LOAD
  *(void **)&w.DevicePoll = dlsym(lib, "wgpuDevicePoll");
  if (!w.DevicePoll) {
    fail_text("wgpu-native has no function", "wgpuDevicePoll");
    return 1;
  }
  WGPUInstanceExtras extras = {.chain = {.sType = (WGPUSType)WGPUSType_InstanceExtras},
                               .backends = WGPUInstanceBackend_Primary};
  WGPUInstanceDescriptor id = {.nextInChain = &extras.chain};
  instance = w.CreateInstance(&id);
  if (!instance) {
    fail_text("no GPU instance", NULL);
    return 1;
  }
  WGPURequestAdapterOptions ao = {.powerPreference = WGPUPowerPreference_HighPerformance};
  w.InstanceRequestAdapter(instance, &ao,
                           (WGPURequestAdapterCallbackInfo){.mode = WGPUCallbackMode_AllowSpontaneous,
                                                            .callback = on_adapter});
  if (!adapter) return 1;
  WGPUAdapterInfo info = {0};
  if (w.AdapterGetInfo(adapter, &info) == WGPUStatus_Success) {
    snprintf(adapter_name, sizeof adapter_name, "%.*s", (int)info.device.length, info.device.data);
    w.AdapterInfoFreeMembers(info);
  }
  WGPUDeviceDescriptor dd = {.uncapturedErrorCallbackInfo = {.callback = on_error}};
  w.AdapterRequestDevice(adapter, &dd,
                         (WGPURequestDeviceCallbackInfo){.mode = WGPUCallbackMode_AllowSpontaneous,
                                                         .callback = on_device});
  if (!device) return 1;
  queue = w.DeviceGetQueue(device);
  return 0;
}
const char *vgpu_error(void) { return error; }
int64_t vgpu_error_count(void) { return errors; }
const char *vgpu_adapter_name(void) { return adapter_name; }

static WGPUTextureFormat format_of(int32_t f) {
  switch (f) {
    case VGPU_FORMAT_BGRA8: return WGPUTextureFormat_BGRA8Unorm;
    case VGPU_FORMAT_RGBA8: return WGPUTextureFormat_RGBA8Unorm;
    case VGPU_FORMAT_R8: return WGPUTextureFormat_R8Unorm;
    case VGPU_FORMAT_RGBA16F: return WGPUTextureFormat_RGBA16Float;
    case VGPU_FORMAT_DEPTH32F: return WGPUTextureFormat_Depth32Float;
    case VGPU_FORMAT_BGRA8_SRGB: return WGPUTextureFormat_BGRA8UnormSrgb;
    case VGPU_FORMAT_RGBA8_SRGB: return WGPUTextureFormat_RGBA8UnormSrgb;
  }
  return WGPUTextureFormat_Undefined;
}
static uint32_t bytes_of(int32_t f) { return f == VGPU_FORMAT_R8 ? 1 : f == VGPU_FORMAT_RGBA16F ? 8 : 4; }

static WGPUCommandEncoder recording(void) {
  if (!encoder) encoder = w.DeviceCreateCommandEncoder(device, NULL);
  return encoder;
}

vgpu_buffer *vgpu_buffer_new(uint64_t size, int32_t usage) {
  WGPUBufferUsage u = WGPUBufferUsage_CopyDst;
  if (usage & VGPU_BUFFER_STORAGE) u |= WGPUBufferUsage_Storage;
  if (usage & VGPU_BUFFER_UNIFORM) u |= WGPUBufferUsage_Uniform;
  if (usage & VGPU_BUFFER_INDEX) u |= WGPUBufferUsage_Index;
  if (usage & VGPU_BUFFER_READ) u |= WGPUBufferUsage_CopySrc;
  if (usage & VGPU_BUFFER_INDIRECT) u |= WGPUBufferUsage_Indirect;
  size = (size + 3) & ~3ull;
  WGPUBufferDescriptor d = {.usage = u, .size = size};
  int64_t before = errors;
  WGPUBuffer b = w.DeviceCreateBuffer(device, &d);
  if (!b || errors != before) return NULL;
  vgpu_buffer *out = malloc(sizeof *out);
  *out = (vgpu_buffer){b, size};
  return out;
}
void vgpu_buffer_write(vgpu_buffer *b, uint64_t offset, const void *data, uint64_t size) {
  if (size) w.QueueWriteBuffer(queue, b->buffer, offset, data, size);
}
void vgpu_buffer_free(vgpu_buffer *b) {
  w.BufferRelease(b->buffer);
  free(b);
}

static void on_map(WGPUMapAsyncStatus status, WGPUStringView message, void *a, void *b) {
  (void)message; (void)b;
  *(int *)a = status == WGPUMapAsyncStatus_Success ? 1 : -1;
}
static WGPUBuffer staging(uint64_t size) {
  WGPUBufferDescriptor d = {.usage = WGPUBufferUsage_CopyDst | WGPUBufferUsage_MapRead, .size = size};
  return w.DeviceCreateBuffer(device, &d);
}
// Submits what was recorded, waits, and gives the mapped bytes (NULL: it failed).
static const uint8_t *mapped(WGPUBuffer b, uint64_t size) {
  vgpu_submit();
  int done = 0;
  w.BufferMapAsync(b, WGPUMapMode_Read, 0, size,
                   (WGPUBufferMapCallbackInfo){.mode = WGPUCallbackMode_AllowSpontaneous, .callback = on_map,
                                               .userdata1 = &done});
  while (!done) w.DevicePoll(device, 1, NULL);
  return done > 0 ? w.BufferGetConstMappedRange(b, 0, size) : NULL;
}
int32_t vgpu_buffer_read(vgpu_buffer *b, uint64_t offset, void *into, uint64_t size) {
  uint64_t padded = (size + 3) & ~3ull;
  WGPUBuffer s = staging(padded);
  w.CommandEncoderCopyBufferToBuffer(recording(), b->buffer, offset, s, 0, padded);
  const uint8_t *p = mapped(s, padded);
  if (p) {
    memcpy(into, p, size);
    w.BufferUnmap(s);
  }
  w.BufferRelease(s);
  return p ? 0 : 1;
}

vgpu_texture *vgpu_texture_new(int32_t width, int32_t height, int32_t format, int32_t usage, int32_t samples) {
  WGPUTextureUsage u = 0;
  if (usage & VGPU_TEXTURE_SAMPLED) u |= WGPUTextureUsage_TextureBinding | WGPUTextureUsage_CopyDst;
  if (usage & VGPU_TEXTURE_TARGET) u |= WGPUTextureUsage_RenderAttachment;
  if (usage & VGPU_TEXTURE_STORAGE) u |= WGPUTextureUsage_StorageBinding;
  if (usage & VGPU_TEXTURE_READ) u |= WGPUTextureUsage_CopySrc;
  WGPUTextureDescriptor d = {.usage = u, .dimension = WGPUTextureDimension_2D,
                             .size = {(uint32_t)width, (uint32_t)height, 1}, .format = format_of(format),
                             .mipLevelCount = 1, .sampleCount = (uint32_t)samples};
  int64_t before = errors;
  WGPUTexture t = w.DeviceCreateTexture(device, &d);
  if (!t || errors != before) return NULL;
  vgpu_texture *out = malloc(sizeof *out);
  *out = (vgpu_texture){t, w.TextureCreateView(t, NULL), width, height, format, 1};
  return out;
}
void vgpu_texture_write(vgpu_texture *t, int32_t x, int32_t y, int32_t width, int32_t height, const void *data,
                        int32_t bytes_per_row) {
  WGPUTexelCopyTextureInfo to = {.texture = t->texture, .origin = {(uint32_t)x, (uint32_t)y, 0},
                                 .aspect = WGPUTextureAspect_All};
  WGPUTexelCopyBufferLayout layout = {.bytesPerRow = (uint32_t)bytes_per_row, .rowsPerImage = (uint32_t)height};
  WGPUExtent3D size = {(uint32_t)width, (uint32_t)height, 1};
  w.QueueWriteTexture(queue, &to, data, (size_t)bytes_per_row * (size_t)height, &layout, &size);
}
int32_t vgpu_texture_read(vgpu_texture *t, void *into, uint64_t size) {
  uint32_t row = (uint32_t)t->width * bytes_of(t->format), padded = (row + 255) & ~255u;
  if (size < (uint64_t)row * (uint64_t)t->height) return 1;
  uint64_t total = (uint64_t)padded * (uint64_t)t->height;
  WGPUBuffer s = staging(total);
  WGPUTexelCopyTextureInfo from = {.texture = t->texture, .aspect = WGPUTextureAspect_All};
  WGPUTexelCopyBufferInfo to = {.layout = {.bytesPerRow = padded, .rowsPerImage = (uint32_t)t->height}, .buffer = s};
  WGPUExtent3D extent = {(uint32_t)t->width, (uint32_t)t->height, 1};
  w.CommandEncoderCopyTextureToBuffer(recording(), &from, &to, &extent);
  const uint8_t *p = mapped(s, total);
  if (p) {
    for (int32_t y = 0; y < t->height; y++) memcpy((uint8_t *)into + (size_t)y * row, p + (size_t)y * padded, row);
    w.BufferUnmap(s);
  }
  w.BufferRelease(s);
  return p ? 0 : 1;
}
int32_t vgpu_texture_width(vgpu_texture *t) { return t->width; }
int32_t vgpu_texture_height(vgpu_texture *t) { return t->height; }
void vgpu_texture_free(vgpu_texture *t) {
  if (!t->owned) return; // a surface's frame
  w.TextureViewRelease(t->view);
  w.TextureRelease(t->texture);
  free(t);
}

vgpu_sampler *vgpu_sampler_new(int32_t linear, int32_t repeat) {
  WGPUFilterMode f = linear ? WGPUFilterMode_Linear : WGPUFilterMode_Nearest;
  WGPUAddressMode a = repeat ? WGPUAddressMode_Repeat : WGPUAddressMode_ClampToEdge;
  WGPUSamplerDescriptor d = {.addressModeU = a, .addressModeV = a, .addressModeW = a, .magFilter = f, .minFilter = f,
                             .mipmapFilter = WGPUMipmapFilterMode_Nearest, .lodMaxClamp = 32, .maxAnisotropy = 1};
  vgpu_sampler *out = malloc(sizeof *out);
  out->sampler = w.DeviceCreateSampler(device, &d);
  return out;
}
void vgpu_sampler_free(vgpu_sampler *s) {
  w.SamplerRelease(s->sampler);
  free(s);
}

vgpu_shader *vgpu_shader_new(const char *wgsl, uint64_t length) {
  WGPUShaderSourceWGSL src = {.chain = {.sType = WGPUSType_ShaderSourceWGSL}, .code = {wgsl, length}};
  WGPUShaderModuleDescriptor d = {.nextInChain = &src.chain};
  int64_t before = errors;
  WGPUShaderModule m = w.DeviceCreateShaderModule(device, &d);
  if (!m || errors != before) return NULL;
  vgpu_shader *out = malloc(sizeof *out);
  out->module = m;
  return out;
}
void vgpu_shader_free(vgpu_shader *s) {
  w.ShaderModuleRelease(s->module);
  free(s);
}

static WGPUCompareFunction compare_of(int32_t c) {
  switch (c) {
    case VGPU_COMPARE_LESS: return WGPUCompareFunction_Less;
    case VGPU_COMPARE_LESS_EQUAL: return WGPUCompareFunction_LessEqual;
    case VGPU_COMPARE_GREATER: return WGPUCompareFunction_Greater;
    case VGPU_COMPARE_GREATER_EQUAL: return WGPUCompareFunction_GreaterEqual;
  }
  return WGPUCompareFunction_Always;
}
static WGPUBlendComponent component(WGPUBlendFactor from, WGPUBlendFactor to) {
  return (WGPUBlendComponent){WGPUBlendOperation_Add, from, to};
}

vgpu_pipeline *vgpu_pipeline_new(vgpu_shader *s, const char *vertex, const char *fragment,
                                 const vgpu_pipeline_desc *p) {
  WGPUBlendComponent over = component(WGPUBlendFactor_One, WGPUBlendFactor_OneMinusSrcAlpha);
  WGPUBlendComponent add = component(WGPUBlendFactor_One, WGPUBlendFactor_One);
  WGPUBlendState blends[] = {{over, over}, {over, over}, {add, add},
                             {component(WGPUBlendFactor_Dst, WGPUBlendFactor_OneMinusSrcAlpha), over}};
  WGPUColorTargetState target = {.format = format_of(p->color_format),
                                 .blend = p->blend ? &blends[p->blend] : NULL, .writeMask = WGPUColorWriteMask_All};
  WGPUFragmentState fs = {.module = s->module, .entryPoint = view(fragment), .targetCount = 1, .targets = &target};
  WGPUStencilFaceState face = {WGPUCompareFunction_Always, WGPUStencilOperation_Keep, WGPUStencilOperation_Keep,
                               WGPUStencilOperation_Keep};
  WGPUDepthStencilState ds = {.format = format_of(p->depth_format),
                              .depthWriteEnabled = p->depth_write ? WGPUOptionalBool_True : WGPUOptionalBool_False,
                              .depthCompare = compare_of(p->depth_compare), .stencilFront = face, .stencilBack = face};
  WGPURenderPipelineDescriptor d = {
      .vertex = {.module = s->module, .entryPoint = view(vertex)},
      .primitive = {.topology = p->strip ? WGPUPrimitiveTopology_TriangleStrip : WGPUPrimitiveTopology_TriangleList,
                    .frontFace = WGPUFrontFace_CCW,
                    .cullMode = p->cull == VGPU_CULL_BACK    ? WGPUCullMode_Back
                                : p->cull == VGPU_CULL_FRONT ? WGPUCullMode_Front
                                                             : WGPUCullMode_None},
      .depthStencil = p->depth_format ? &ds : NULL,
      .multisample = {.count = (uint32_t)p->samples, .mask = 0xffffffff},
      .fragment = p->color_format ? &fs : NULL};
  int64_t before = errors;
  WGPURenderPipeline r = w.DeviceCreateRenderPipeline(device, &d);
  if (!r || errors != before) return NULL;
  vgpu_pipeline *out = calloc(1, sizeof *out);
  out->render = r;
  return out;
}
vgpu_pipeline *vgpu_compute_new(vgpu_shader *s, const char *entry) {
  WGPUComputePipelineDescriptor d = {.compute = {.module = s->module, .entryPoint = view(entry)}};
  int64_t before = errors;
  WGPUComputePipeline c = w.DeviceCreateComputePipeline(device, &d);
  if (!c || errors != before) return NULL;
  vgpu_pipeline *out = calloc(1, sizeof *out);
  out->compute = c;
  return out;
}
void vgpu_pipeline_free(vgpu_pipeline *p) {
  if (p->render) w.RenderPipelineRelease(p->render);
  if (p->compute) w.ComputePipelineRelease(p->compute);
  free(p);
}

vgpu_bindings *vgpu_bindings_new(vgpu_pipeline *p, int32_t group, const vgpu_binding *entries, int32_t count) {
  WGPUBindGroupEntry e[16];
  if (count > 16) {
    fail_text("more than 16 bindings in a group", NULL);
    return NULL;
  }
  memset(e, 0, sizeof e);
  for (int32_t i = 0; i < count; i++) {
    e[i].binding = (uint32_t)entries[i].slot;
    if (entries[i].kind == VGPU_BIND_BUFFER) {
      vgpu_buffer *b = entries[i].resource;
      e[i].buffer = b->buffer;
      e[i].offset = entries[i].offset;
      e[i].size = entries[i].size ? entries[i].size : b->size - entries[i].offset;
    } else if (entries[i].kind == VGPU_BIND_TEXTURE) {
      e[i].textureView = ((vgpu_texture *)entries[i].resource)->view;
    } else {
      e[i].sampler = ((vgpu_sampler *)entries[i].resource)->sampler;
    }
  }
  int64_t before = errors;
  WGPUBindGroupLayout layout = p->render ? w.RenderPipelineGetBindGroupLayout(p->render, (uint32_t)group)
                                         : w.ComputePipelineGetBindGroupLayout(p->compute, (uint32_t)group);
  WGPUBindGroupDescriptor d = {.layout = layout, .entryCount = (size_t)count, .entries = e};
  WGPUBindGroup g = w.DeviceCreateBindGroup(device, &d);
  w.BindGroupLayoutRelease(layout);
  if (!g || errors != before) return NULL;
  vgpu_bindings *out = malloc(sizeof *out);
  out->group = g;
  return out;
}
void vgpu_bindings_free(vgpu_bindings *b) {
  w.BindGroupRelease(b->group);
  free(b);
}

vgpu_surface *vgpu_surface_new(void *handle) {
#ifdef __APPLE__
  WGPUSurfaceSourceMetalLayer src = {.chain = {.sType = WGPUSType_SurfaceSourceMetalLayer}, .layer = handle};
#else
#error "epics E13 and E14: this platform's surface source"
#endif
  WGPUSurfaceDescriptor d = {.nextInChain = &src.chain};
  WGPUSurface s = w.InstanceCreateSurface(instance, &d);
  if (!s) return NULL;
  vgpu_surface *out = calloc(1, sizeof *out);
  out->surface = s;
  return out;
}
int32_t vgpu_surface_configure(vgpu_surface *s, int32_t width, int32_t height, int32_t format, int32_t vsync,
                               int32_t latency) {
  WGPUSurfaceConfigurationExtras extras = {
      .chain = {.sType = (WGPUSType)WGPUSType_SurfaceConfigurationExtras},
      .desiredMaximumFrameLatency = (uint32_t)latency};
  WGPUSurfaceConfiguration c = {.nextInChain = &extras.chain, .device = device, .format = format_of(format),
                                .usage = WGPUTextureUsage_RenderAttachment, .width = (uint32_t)width,
                                .height = (uint32_t)height, .alphaMode = WGPUCompositeAlphaMode_Auto,
                                .presentMode = vsync ? WGPUPresentMode_Fifo : WGPUPresentMode_Immediate};
  int64_t before = errors;
  w.SurfaceConfigure(s->surface, &c);
  s->frame.width = width;
  s->frame.height = height;
  s->frame.format = format;
  return errors != before;
}
vgpu_texture *vgpu_surface_acquire(vgpu_surface *s) {
  WGPUSurfaceTexture t = {0};
  w.SurfaceGetCurrentTexture(s->surface, &t);
  if (t.status != WGPUSurfaceGetCurrentTextureStatus_SuccessOptimal &&
      t.status != WGPUSurfaceGetCurrentTextureStatus_SuccessSuboptimal) {
    if (t.texture) w.TextureRelease(t.texture);
    return NULL;
  }
  s->frame.texture = t.texture;
  s->frame.view = w.TextureCreateView(t.texture, NULL);
  return &s->frame;
}
void vgpu_surface_present(vgpu_surface *s) {
  w.SurfacePresent(s->surface);
  w.TextureViewRelease(s->frame.view);
  w.TextureRelease(s->frame.texture);
  s->frame.view = NULL;
  s->frame.texture = NULL;
}
void vgpu_surface_free(vgpu_surface *s) {
  w.SurfaceRelease(s->surface);
  free(s);
}

void vgpu_pass_begin(const vgpu_pass_desc *p) {
  WGPURenderPassColorAttachment color = {
      .view = p->color ? p->color->view : NULL, .depthSlice = WGPU_DEPTH_SLICE_UNDEFINED,
      .resolveTarget = p->resolve ? p->resolve->view : NULL,
      .loadOp = p->clear ? WGPULoadOp_Clear : WGPULoadOp_Load,
      .storeOp = p->resolve ? WGPUStoreOp_Discard : WGPUStoreOp_Store, .clearValue = {p->r, p->g, p->b, p->a}};
  WGPURenderPassDepthStencilAttachment depth = {
      .view = p->depth ? p->depth->view : NULL, .depthLoadOp = p->clear_depth ? WGPULoadOp_Clear : WGPULoadOp_Load,
      .depthStoreOp = WGPUStoreOp_Store, .depthClearValue = (float)p->depth_value};
  WGPURenderPassDescriptor d = {.colorAttachmentCount = p->color ? 1 : 0, .colorAttachments = &color,
                                .depthStencilAttachment = p->depth ? &depth : NULL};
  pass = w.CommandEncoderBeginRenderPass(recording(), &d);
}
void vgpu_pass_pipeline(vgpu_pipeline *p) { w.RenderPassEncoderSetPipeline(pass, p->render); }
void vgpu_pass_bind(int32_t group, vgpu_bindings *b) {
  w.RenderPassEncoderSetBindGroup(pass, (uint32_t)group, b->group, 0, NULL);
}
void vgpu_pass_scissor(int32_t x, int32_t y, int32_t width, int32_t height) {
  w.RenderPassEncoderSetScissorRect(pass, (uint32_t)x, (uint32_t)y, (uint32_t)width, (uint32_t)height);
}
void vgpu_pass_index(vgpu_buffer *b, int32_t wide) {
  w.RenderPassEncoderSetIndexBuffer(pass, b->buffer, wide ? WGPUIndexFormat_Uint32 : WGPUIndexFormat_Uint16, 0,
                                    b->size);
}
void vgpu_pass_draw(int32_t vertices, int32_t instances, int32_t first_vertex, int32_t first_instance) {
  w.RenderPassEncoderDraw(pass, (uint32_t)vertices, (uint32_t)instances, (uint32_t)first_vertex,
                          (uint32_t)first_instance);
}
void vgpu_pass_draw_indexed(int32_t indices, int32_t instances, int32_t first_index, int32_t base_vertex,
                            int32_t first_instance) {
  w.RenderPassEncoderDrawIndexed(pass, (uint32_t)indices, (uint32_t)instances, (uint32_t)first_index, base_vertex,
                                 (uint32_t)first_instance);
}
void vgpu_pass_end(void) {
  w.RenderPassEncoderEnd(pass);
  w.RenderPassEncoderRelease(pass);
  pass = NULL;
}
void vgpu_compute_begin(void) { compute = w.CommandEncoderBeginComputePass(recording(), NULL); }
void vgpu_compute_pipeline(vgpu_pipeline *p) { w.ComputePassEncoderSetPipeline(compute, p->compute); }
void vgpu_compute_bind(int32_t group, vgpu_bindings *b) {
  w.ComputePassEncoderSetBindGroup(compute, (uint32_t)group, b->group, 0, NULL);
}
void vgpu_compute_dispatch(int32_t x, int32_t y, int32_t z) {
  w.ComputePassEncoderDispatchWorkgroups(compute, (uint32_t)x, (uint32_t)y, (uint32_t)z);
}
void vgpu_compute_end(void) {
  w.ComputePassEncoderEnd(compute);
  w.ComputePassEncoderRelease(compute);
  compute = NULL;
}
void vgpu_copy_texture(vgpu_texture *from, vgpu_texture *to) {
  WGPUTexelCopyTextureInfo a = {.texture = from->texture, .aspect = WGPUTextureAspect_All};
  WGPUTexelCopyTextureInfo b = {.texture = to->texture, .aspect = WGPUTextureAspect_All};
  WGPUExtent3D size = {(uint32_t)from->width, (uint32_t)from->height, 1};
  w.CommandEncoderCopyTextureToTexture(recording(), &a, &b, &size);
}
void vgpu_submit(void) {
  if (!encoder) return;
  WGPUCommandBuffer c = w.CommandEncoderFinish(encoder, NULL);
  w.CommandEncoderRelease(encoder);
  encoder = NULL;
  if (!c) return;
  w.QueueSubmit(queue, 1, &c);
  w.CommandBufferRelease(c);
}
void vgpu_wait(void) {
  vgpu_submit();
  w.DevicePoll(device, 1, NULL);
}
