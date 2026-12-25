// A spike, no part of velvet: what this machine's card gives of textures, and whether an array of them that is read by number
// works on it. `run.sh` builds and runs it. It opens no window, and asks wgpu for the same backend as velvet-gpu does.
//
// It draws the same picture twice, N squares with a texture each: with a bind group and a draw call for each, and with one of
// both, where the shader picks the texture by the square's number. Then a third way: textures of one size are layers of a few large
// ones, and the array holds these, beside some that are alone. A layer can be filled while all is in use, with no new bind group;
// and without arrays of textures each large one is a draw call. All pictures must be the same byte for byte, and right.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <webgpu/webgpu.h>
#include <webgpu/wgpu.h>

#ifdef _WIN32
#include <windows.h>
static void *library(const char *path) { return (void *)LoadLibraryA(path); }
static void *find(void *lib, const char *name) { return (void *)GetProcAddress((HMODULE)lib, name); }
enum { BACKENDS = WGPUInstanceBackend_DX12 };
#else
#include <dlfcn.h>
static void *library(const char *path) { return dlopen(path, RTLD_NOW); }
static void *find(void *lib, const char *name) { return dlsym(lib, name); }
enum { BACKENDS = WGPUInstanceBackend_Primary };
#endif

#define FUNCTIONS(X)                                                                                                            \
  X(CreateInstance) X(InstanceRequestAdapter) X(AdapterGetInfo) X(AdapterGetLimits) X(AdapterHasFeature)                        \
  X(AdapterRequestDevice) X(DeviceGetQueue) X(DeviceCreateShaderModule) X(DeviceCreateBindGroupLayout)                          \
  X(DeviceCreatePipelineLayout) X(DeviceCreateRenderPipeline) X(DeviceCreateBindGroup) X(DeviceCreateBuffer)                    \
  X(DeviceCreateTexture) X(TextureCreateView) X(DeviceCreateSampler) X(DeviceCreateQuerySet) X(DeviceCreateCommandEncoder)      \
  X(QueueWriteTexture) X(QueueSubmit) X(CommandEncoderBeginRenderPass) X(CommandEncoderResolveQuerySet)                         \
  X(CommandEncoderCopyBufferToBuffer) X(CommandEncoderCopyTextureToBuffer) X(CommandEncoderFinish) X(CommandEncoderRelease)     \
  X(CommandBufferRelease) X(RenderPassEncoderSetPipeline) X(RenderPassEncoderSetBindGroup) X(RenderPassEncoderDraw)             \
  X(RenderPassEncoderEnd) X(RenderPassEncoderRelease) X(BufferMapAsync) X(BufferGetConstMappedRange) X(BufferUnmap)             \
  X(BindGroupRelease)
#define FIELD(name) static WGPUProc##name name;
FUNCTIONS(FIELD)
static WGPUBool (*DevicePoll)(WGPUDevice, WGPUBool, const WGPUSubmissionIndex *);
static float (*QueueGetTimestampPeriod)(WGPUQueue);

enum { SIDE = 1024, FRAMES = 41, IMAGE = 64, LAYERS = 256, ALONE = 8, CALLS = 50 };
static WGPUAdapter adapter;
static WGPUDevice device;
static WGPUQueue queue;
static WGPUTexture target;
static WGPUTextureView target_view;
static WGPUQuerySet clocks; // NULL: passes can't be timed
static WGPUBuffer resolved, read_times, read_picture;
static int errors;

static WGPUStringView text(const char *s) { return (WGPUStringView){s, WGPU_STRLEN}; }
static double now_us(void) {
  struct timespec t;
  timespec_get(&t, TIME_UTC);
  return (double)t.tv_sec * 1e6 + (double)t.tv_nsec / 1e3;
}
static int by_size(const void *a, const void *b) {
  double x = *(const double *)a, y = *(const double *)b;
  return (x > y) - (x < y);
}

static void on_error(WGPUDevice const *d, WGPUErrorType type, WGPUStringView why, void *a, void *b) {
  (void)d; (void)type; (void)a; (void)b;
  if (errors++ < 3) printf("  ERROR %.*s\n", (int)why.length, why.data);
}
static void on_adapter(WGPURequestAdapterStatus s, WGPUAdapter got, WGPUStringView why, void *a, void *b) {
  (void)a; (void)b;
  if (s == WGPURequestAdapterStatus_Success) adapter = got;
  else printf("no adapter: %.*s\n", (int)why.length, why.data);
}
static void on_device(WGPURequestDeviceStatus s, WGPUDevice got, WGPUStringView why, void *a, void *b) {
  (void)a; (void)b;
  if (s == WGPURequestDeviceStatus_Success) device = got;
  else printf("no device: %.*s\n", (int)why.length, why.data);
}
static void on_map(WGPUMapAsyncStatus s, WGPUStringView why, void *done, void *b) {
  (void)why; (void)b;
  *(int *)done = s == WGPUMapAsyncStatus_Success ? 1 : -1;
}
static const void *mapped(WGPUBuffer b, size_t size) {
  int done = 0;
  BufferMapAsync(b, WGPUMapMode_Read, 0, size,
                 (WGPUBufferMapCallbackInfo){.mode = WGPUCallbackMode_AllowSpontaneous, .callback = on_map, .userdata1 = &done});
  DevicePoll(device, 1, NULL); // (until all that was sent is done)
  return done == 1 ? BufferGetConstMappedRange(b, 0, size) : NULL;
}

static const char *CORNERS =
    "struct V { @builtin(position) pos: vec4f, @location(0) uv: vec2f, @location(1) @interpolate(flat) which: u32 }\n"
    "@vertex fn vs(@builtin(vertex_index) v: u32, @builtin(instance_index) i: u32) -> V {\n"
    "  let c = vec2f(f32(v & 1u), f32(v >> 1u));\n"
    "  let p = (vec2f(f32(i %% %du), f32(i / %du)) + c) / %d.0 * 2.0 - 1.0;\n"
    "  return V(vec4f(p.x, -p.y, 0.0, 1.0), c, i);\n"
    "}\n%s";

static WGPURenderPipeline pipeline(int across, const char *rest, WGPUBindGroupLayout layout, const char *name) {
  static char wgsl[16384];
  snprintf(wgsl, sizeof wgsl, CORNERS, across, across, across, rest);
  double from = now_us();
  WGPUShaderSourceWGSL src = {.chain = {.sType = WGPUSType_ShaderSourceWGSL}, .code = text(wgsl)};
  WGPUShaderModule m = DeviceCreateShaderModule(device, &(WGPUShaderModuleDescriptor){.nextInChain = &src.chain});
  WGPUPipelineLayout all = layout ? DeviceCreatePipelineLayout(device, &(WGPUPipelineLayoutDescriptor){
                                        .bindGroupLayoutCount = 1, .bindGroupLayouts = &layout}) : NULL;
  WGPUColorTargetState color = {.format = WGPUTextureFormat_RGBA8Unorm, .writeMask = WGPUColorWriteMask_All};
  WGPUFragmentState fs = {.module = m, .entryPoint = text("fs"), .targetCount = 1, .targets = &color};
  WGPURenderPipeline p = DeviceCreateRenderPipeline(device, &(WGPURenderPipelineDescriptor){
      .layout = all, .vertex = {.module = m, .entryPoint = text("vs")},
      .primitive = {.topology = WGPUPrimitiveTopology_TriangleStrip}, .multisample = {.count = 1, .mask = ~0u}, .fragment = &fs});
  printf("  %s: shader and pipeline made in %.1f ms\n", name, (now_us() - from) / 1e3);
  return p;
}
// Without a layout wgpu makes one from the shader, but never one for an array: this is what it needs.
static WGPUBindGroupLayout layout_with(uint32_t textures, WGPUTextureViewDimension shape) { // 0: a single one
  WGPUBindGroupLayoutEntryExtras many = {
      .chain = {.sType = (WGPUSType)WGPUSType_BindGroupLayoutEntryExtras}, .count = textures};
  WGPUBindGroupLayoutEntry e[2] = {
      {.nextInChain = textures ? &many.chain : NULL, .binding = 0, .visibility = WGPUShaderStage_Fragment,
       .texture = {.sampleType = WGPUTextureSampleType_Float, .viewDimension = shape}},
      {.binding = 1, .visibility = WGPUShaderStage_Fragment, .sampler = {.type = WGPUSamplerBindingType_Filtering}}};
  return DeviceCreateBindGroupLayout(device, &(WGPUBindGroupLayoutDescriptor){.entryCount = 2, .entries = e});
}
static WGPUBindGroup group_of(WGPUBindGroupLayout l, const WGPUTextureView *views, size_t count, int array, WGPUSampler s) {
  WGPUBindGroupEntryExtras many = {.chain = {.sType = (WGPUSType)WGPUSType_BindGroupEntryExtras},
                                   .textureViews = views, .textureViewCount = count};
  WGPUBindGroupEntry e[2] = {{.binding = 0}, {.binding = 1, .sampler = s}};
  if (array) e[0].nextInChain = &many.chain;
  else e[0].textureView = views[0];
  return DeviceCreateBindGroup(device, &(WGPUBindGroupDescriptor){.layout = l, .entryCount = 2, .entries = e});
}

// Draws FRAMES pictures and leaves the last in `picture`: `calls` draw calls with as many squares each (0: LAYERS in each), and before each the next
// of the `count` groups is bound.
static void frames(const char *name, WGPURenderPipeline p, const WGPUBindGroup *groups, uint32_t count, uint32_t squares,
                   uint32_t calls, uint8_t *picture) {
  double cpu[FRAMES], gpu[FRAMES];
  int timed = 0;
  double tick = clocks ? QueueGetTimestampPeriod(queue) / 1e3 : 0;
  for (int f = 0; f < FRAMES; f++) {
    double from = now_us();
    WGPUCommandEncoder e = DeviceCreateCommandEncoder(device, NULL);
    WGPURenderPassColorAttachment a = {.view = target_view, .depthSlice = WGPU_DEPTH_SLICE_UNDEFINED,
                                       .loadOp = WGPULoadOp_Clear, .storeOp = WGPUStoreOp_Store};
    WGPUPassTimestampWrites t = {.querySet = clocks, .beginningOfPassWriteIndex = 0, .endOfPassWriteIndex = 1};
    WGPURenderPassEncoder pass = CommandEncoderBeginRenderPass(e, &(WGPURenderPassDescriptor){
        .colorAttachmentCount = 1, .colorAttachments = &a, .timestampWrites = clocks ? &t : NULL});
    RenderPassEncoderSetPipeline(pass, p);
    uint32_t each = calls ? (squares + calls - 1) / calls : LAYERS;
    for (uint32_t i = 0; i * each < squares; i++) {
      RenderPassEncoderSetBindGroup(pass, 0, groups[i % count], 0, NULL);
      RenderPassEncoderDraw(pass, 4, squares - i * each < each ? squares - i * each : each, 0, i * each);
    }
    RenderPassEncoderEnd(pass);
    RenderPassEncoderRelease(pass);
    CommandEncoderCopyTextureToBuffer(
        e, &(WGPUTexelCopyTextureInfo){.texture = target},
        &(WGPUTexelCopyBufferInfo){.layout = {.bytesPerRow = SIDE * 4, .rowsPerImage = SIDE}, .buffer = read_picture},
        &(WGPUExtent3D){SIDE, SIDE, 1});
    WGPUCommandBuffer c = CommandEncoderFinish(e, NULL);
    QueueSubmit(queue, 1, &c);
    cpu[f] = now_us() - from;
    CommandBufferRelease(c);
    CommandEncoderRelease(e);
    const void *all = mapped(read_picture, SIDE * SIDE * 4); // (and waits for the card, so that pictures don't queue)
    if (all) memcpy(picture, all, SIDE * SIDE * 4);
    BufferUnmap(read_picture);
    if (!clocks) continue;
    // Only now that the pass is done: Metal writes its end later than a copy in the same commands would read it.
    e = DeviceCreateCommandEncoder(device, NULL);
    CommandEncoderResolveQuerySet(e, clocks, 0, 2, resolved, 0);
    CommandEncoderCopyBufferToBuffer(e, resolved, 0, read_times, 0, 16);
    c = CommandEncoderFinish(e, NULL);
    QueueSubmit(queue, 1, &c);
    CommandBufferRelease(c);
    CommandEncoderRelease(e);
    const uint64_t *at = mapped(read_times, 16);
    if (at && at[1] > at[0]) gpu[timed++] = (double)(at[1] - at[0]) * tick;
    BufferUnmap(read_times);
  }
  qsort(cpu, FRAMES, sizeof *cpu, by_size);
  qsort(gpu, (size_t)timed, sizeof *gpu, by_size);
  printf("  %s: processor %.0f us (best %.0f), ", name, cpu[FRAMES / 2], cpu[0]);
  if (timed) printf("card %.0f us (best %.0f)", gpu[timed / 2], gpu[0]);
  else printf("card not timed");
  printf(clocks && timed < FRAMES ? "; %d of %d pictures ended before they began, by the card's clock\n" : "\n", FRAMES - timed, FRAMES);
}

// How many squares haven't the colour of their texture in the middle.
static uint32_t wrong(const uint8_t *picture, uint32_t squares, int across) {
  uint32_t bad = 0;
  for (uint32_t i = 0; i < squares; i++) {
    int x = (int)(((double)(i % (uint32_t)across) + 0.5) * SIDE / across);
    int y = (int)(((double)(i / (uint32_t)across) + 0.5) * SIDE / across);
    const uint8_t *at = picture + (y * SIDE + x) * 4;
    bad += at[0] != (i & 255) || at[1] != (i >> 8 & 255) || at[2] != 77;
  }
  return bad;
}

// One draw call that reads `count` textures of its own bindings, as far as the higher limit goes.
static void many_slots(uint32_t count, const WGPUTextureView *views, WGPUSampler sampler, uint8_t *picture) {
  static char rest[12000];
  size_t n = 0;
  for (uint32_t i = 0; i < count; i++)
    n += (size_t)snprintf(rest + n, sizeof rest - n, "@group(0) @binding(%u) var t%u: texture_2d<f32>;\n", i, i);
  n += (size_t)snprintf(rest + n, sizeof rest - n, "@group(0) @binding(%u) var s: sampler;\n@fragment fn fs(in: V) -> "
                                                   "@location(0) vec4f {\n  var c = vec4f(0.0);\n", count);
  for (uint32_t i = 0; i < count; i++)
    n += (size_t)snprintf(rest + n, sizeof rest - n, "  if (in.which == %uu) { c = textureSampleLevel(t%u, s, in.uv, 0.0); }\n", i, i);
  snprintf(rest + n, sizeof rest - n, "  return c;\n}");
  int before = errors, across = 1;
  while ((uint32_t)(across * across) < count) across++;
  WGPUBindGroupLayoutEntry e[65] = {0};
  WGPUBindGroupEntry g[65] = {0};
  for (uint32_t i = 0; i < count; i++) {
    e[i] = (WGPUBindGroupLayoutEntry){.binding = i, .visibility = WGPUShaderStage_Fragment,
        .texture = {.sampleType = WGPUTextureSampleType_Float, .viewDimension = WGPUTextureViewDimension_2D}};
    g[i] = (WGPUBindGroupEntry){.binding = i, .textureView = views[i]};
  }
  e[count] = (WGPUBindGroupLayoutEntry){.binding = count, .visibility = WGPUShaderStage_Fragment,
                                        .sampler = {.type = WGPUSamplerBindingType_Filtering}};
  g[count] = (WGPUBindGroupEntry){.binding = count, .sampler = sampler};
  WGPUBindGroupLayout l = DeviceCreateBindGroupLayout(
      device, &(WGPUBindGroupLayoutDescriptor){.entryCount = count + 1, .entries = e});
  WGPURenderPipeline p = pipeline(across, rest, l, "slots of their own");
  WGPUBindGroup b = DeviceCreateBindGroup(device, &(WGPUBindGroupDescriptor){.layout = l, .entryCount = count + 1, .entries = g});
  if (errors == before) frames("slots of their own", p, &b, 1, count, 1, picture);
  printf("  %u textures in slots of their own: %s\n", count,
         errors != before ? "FAILED" : wrong(picture, count, across) ? "WRONG PICTURE" : "right");
}

static WGPUTexture texture_of(uint32_t layers) {
  return DeviceCreateTexture(device, &(WGPUTextureDescriptor){
      .usage = WGPUTextureUsage_TextureBinding | WGPUTextureUsage_CopyDst, .dimension = WGPUTextureDimension_2D,
      .size = {IMAGE, IMAGE, layers}, .format = WGPUTextureFormat_RGBA8Unorm, .mipLevelCount = 1, .sampleCount = 1});
}
// Gives a layer the colour of square `i`.
static void fill(WGPUTexture t, uint32_t layer, uint32_t i) {
  static uint8_t pixels[IMAGE * IMAGE * 4];
  for (int k = 0; k < IMAGE * IMAGE; k++) memcpy(pixels + k * 4, (uint8_t[]){(uint8_t)i, (uint8_t)(i >> 8), 77, 255}, 4);
  QueueWriteTexture(queue, &(WGPUTexelCopyTextureInfo){.texture = t, .origin = {0, 0, layer}}, pixels, sizeof pixels,
                    &(WGPUTexelCopyBufferLayout){.bytesPerRow = IMAGE * 4, .rowsPerImage = IMAGE}, &(WGPUExtent3D){IMAGE, IMAGE, 1});
}
static WGPUTextureView layers_of(WGPUTexture t, uint32_t layers) {
  return TextureCreateView(t, &(WGPUTextureViewDescriptor){.dimension = WGPUTextureViewDimension_2DArray, .mipLevelCount = 1,
                                                           .arrayLayerCount = layers});
}
static int told(const char *name, const uint8_t *picture, const uint8_t *one, uint32_t squares, int across, int before) {
  uint32_t off = wrong(picture, squares, across);
  int same = !memcmp(one, picture, SIDE * SIDE * 4);
  printf("  %s: %s, %s\n", name, errors != before ? "FAILED" : off ? "WRONG PICTURE" : "right",
         same ? "the same picture byte for byte" : "ANOTHER PICTURE than one by one");
  return errors != before || off || !same;
}
// The squares' textures as layers of large ones. Gives how much was wrong.
static uint32_t layers(uint32_t squares, int across, int arrays, WGPUSampler sampler, const uint8_t *one, uint8_t *picture) {
  uint32_t pages = (squares + LAYERS - 1) / LAYERS, bad = 0;
  int before = errors;
  WGPUTexture page[64], alone[ALONE];
  WGPUTextureView views[64 + ALONE];
  WGPUBindGroup groups[64];
  for (uint32_t p = 0; p < pages; p++) views[p] = layers_of(page[p] = texture_of(LAYERS), LAYERS);
  for (uint32_t i = 0; i < squares; i++) fill(page[i / LAYERS], i % LAYERS, i);
  printf("the same as layers of %u textures:\n", pages);
  WGPUBindGroupLayout single = layout_with(0, WGPUTextureViewDimension_2DArray);
  WGPURenderPipeline p = pipeline(across,
      "@group(0) @binding(0) var page: texture_2d_array<f32>;\n@group(0) @binding(1) var s: sampler;\n"
      "@fragment fn fs(in: V) -> @location(0) vec4f { return textureSample(page, s, in.uv, in.which % 256u); }", single,
      "a draw call for each, no arrays");
  for (uint32_t i = 0; i < pages; i++) groups[i] = group_of(single, &views[i], 1, 0, sampler);
  // (Whole pages in each call, so there are as many as pages.)
  frames("a draw call for each, no arrays", p, groups, pages, squares, 0, picture);
  bad += (uint32_t)told("a draw call for each, no arrays", picture, one, squares, across, before);
  if (!arrays) return bad;

  // The first squares' textures are alone, as an app's own are.
  for (uint32_t i = 0; i < ALONE; i++) {
    alone[i] = texture_of(1);
    fill(alone[i], 0, i);
    fill(page[0], i, 9999); // (seen if it is read all the same)
    views[pages + i] = layers_of(alone[i], 1);
  }
  static char rest[640];
  snprintf(rest, sizeof rest,
           "@group(0) @binding(0) var images: binding_array<texture_2d_array<f32>, %u>;\n@group(0) @binding(1) var s: sampler;\n"
           "@fragment fn fs(in: V) -> @location(0) vec4f {\n  let alone = in.which < %uu;\n"
           "  let page = select(in.which / 256u, %uu + in.which, alone);\n"
           "  return textureSample(images[page], s, in.uv, select(in.which %% 256u, 0u, alone));\n}", pages + ALONE, ALONE, pages);
  WGPUBindGroupLayout array = layout_with(pages + ALONE, WGPUTextureViewDimension_2DArray);
  p = pipeline(across, rest, array, "an array of them");
  double from = now_us();
  WGPUBindGroup g = group_of(array, views, pages + ALONE, 1, sampler);
  printf("  an array of them: a group of %u made in %.0f us\n", pages + ALONE, now_us() - from);
  frames("an array of them, 1 draw call", p, &g, 1, squares, 1, picture);
  bad += (uint32_t)told("an array of them", picture, one, squares, across, before);
  // A layer that all this uses gets another image, and the same group is drawn with.
  uint32_t i = squares - 1;
  fill(page[i / LAYERS], i % LAYERS, 4321);
  frames("a layer filled anew, the same group", p, &g, 1, squares, 1, picture);
  int x = (int)(((double)(i % (uint32_t)across) + 0.5) * SIDE / across), y = (int)(((double)(i / (uint32_t)across) + 0.5) * SIDE / across);
  const uint8_t *at = picture + (y * SIDE + x) * 4;
  int there = at[0] == (4321 & 255) && at[1] == 4321 >> 8 && wrong(picture, squares, across) == 1;
  printf("  a layer filled anew: %s\n", errors != before ? "FAILED" : there ? "right" : "WRONG PICTURE");
  return bad + !there;
}

int main(int argc, char **argv) {
  if (argc < 2) return printf("probe <the library> [how many textures] [low]\n"), 2;
  int low = argc > 3 && !strcmp(argv[3], "low"); // the card that takes less power, where there are two
  uint32_t squares = argc > 2 ? (uint32_t)atoi(argv[2]) : 1000;
  if (squares < 64 || squares > 16384) return printf("64 to 16384 textures\n"), 2;
  void *lib = library(argv[1]);
  if (!lib) return printf("cannot load %s\n", argv[1]), 1;
#define LOAD(name) \
  if (!(name = (WGPUProc##name)find(lib, "wgpu" #name))) return printf("the library has no wgpu%s\n", #name), 1;
  FUNCTIONS(LOAD)
  *(void **)&DevicePoll = find(lib, "wgpuDevicePoll");
  *(void **)&QueueGetTimestampPeriod = find(lib, "wgpuQueueGetTimestampPeriod");

  WGPUInstanceExtras which = {.chain = {.sType = (WGPUSType)WGPUSType_InstanceExtras}, .backends = BACKENDS};
  WGPUInstance instance = CreateInstance(&(WGPUInstanceDescriptor){.nextInChain = &which.chain});
  InstanceRequestAdapter(instance, &(WGPURequestAdapterOptions){.powerPreference = low ? WGPUPowerPreference_LowPower : WGPUPowerPreference_HighPerformance},
                         (WGPURequestAdapterCallbackInfo){.mode = WGPUCallbackMode_AllowSpontaneous, .callback = on_adapter});
  if (!adapter) return 1;
  WGPUAdapterInfo info = {0};
  AdapterGetInfo(adapter, &info);
  if (info.adapterType == WGPUAdapterType_CPU) printf("(no card: the processor draws)\n");
  static const char *const backends[] = {"?", "null", "WebGPU", "D3D11", "D3D12", "Metal", "Vulkan", "OpenGL", "OpenGL ES"};
  printf("card: %.*s; driver: %.*s; %s\n", (int)info.device.length, info.device.data, (int)info.description.length,
         info.description.data, (uint32_t)info.backendType < 9 ? backends[info.backendType] : "?");

  WGPUNativeLimits more = WGPU_NATIVE_LIMITS_INIT;
  WGPULimits has = WGPU_LIMITS_INIT;
  has.nextInChain = (WGPUChainedStruct *)&more;
  AdapterGetLimits(adapter, &has);
  printf("a shader stage: %u textures, %u samplers, %u storage buffers, %u uniform buffers\n", has.maxSampledTexturesPerShaderStage,
         has.maxSamplersPerShaderStage, has.maxStorageBuffersPerShaderStage, has.maxUniformBuffersPerShaderStage);
  printf("groups: %u, with %u bindings each\n", has.maxBindGroups, has.maxBindingsPerBindGroup);
  printf("arrays: %u elements a stage, %u of them samplers; %u bindings alive\n", more.maxBindingArrayElementsPerShaderStage,
         more.maxBindingArraySamplerElementsPerShaderStage, more.maxNonSamplerBindings);
  static const struct { uint32_t feature; const char *name; } asked[] = {
      {WGPUNativeFeature_TextureBindingArray, "arrays of textures"},
      {WGPUNativeFeature_SampledTextureAndStorageBufferArrayNonUniformIndexing, "any number in one draw call"},
      {WGPUNativeFeature_PartiallyBoundBindingArray, "arrays that aren't full"},
      {WGPUFeatureName_TimestampQuery, "timed passes"}};
  WGPUFeatureName wanted[4];
  size_t n = 0;
  int can[4];
  for (int i = 0; i < 4; i++) {
    can[i] = AdapterHasFeature(adapter, (WGPUFeatureName)asked[i].feature) != 0;
    if (can[i]) wanted[n++] = (WGPUFeatureName)asked[i].feature;
    printf("%s: %s\n", asked[i].name, can[i] ? "yes" : "no");
  }

  uint32_t slots = has.maxSampledTexturesPerShaderStage < 64 ? has.maxSampledTexturesPerShaderStage : 64;
  uint32_t room = squares * 4 < more.maxBindingArrayElementsPerShaderStage ? squares * 4 : more.maxBindingArrayElementsPerShaderStage;
  int arrays = can[0] && can[1] && room >= squares;
  WGPUNativeLimits ask_more = WGPU_NATIVE_LIMITS_INIT;
  if (can[0]) ask_more.maxBindingArrayElementsPerShaderStage = room;
  WGPULimits ask = WGPU_LIMITS_INIT;
  ask.nextInChain = (WGPUChainedStruct *)&ask_more;
  ask.maxSampledTexturesPerShaderStage = slots;
  AdapterRequestDevice(adapter, &(WGPUDeviceDescriptor){.requiredLimits = &ask, .requiredFeatures = wanted,
                           .requiredFeatureCount = n, .uncapturedErrorCallbackInfo = {.callback = on_error}},
                       (WGPURequestDeviceCallbackInfo){.mode = WGPUCallbackMode_AllowSpontaneous, .callback = on_device});
  if (!device) return 1;
  queue = DeviceGetQueue(device);

  target = DeviceCreateTexture(device, &(WGPUTextureDescriptor){
      .usage = WGPUTextureUsage_RenderAttachment | WGPUTextureUsage_CopySrc, .dimension = WGPUTextureDimension_2D,
      .size = {SIDE, SIDE, 1}, .format = WGPUTextureFormat_RGBA8Unorm, .mipLevelCount = 1, .sampleCount = 1});
  target_view = TextureCreateView(target, NULL);
  read_picture = DeviceCreateBuffer(device, &(WGPUBufferDescriptor){
      .usage = WGPUBufferUsage_MapRead | WGPUBufferUsage_CopyDst, .size = SIDE * SIDE * 4});
  if (can[3]) {
    clocks = DeviceCreateQuerySet(device, &(WGPUQuerySetDescriptor){.type = WGPUQueryType_Timestamp, .count = 2});
    resolved = DeviceCreateBuffer(device, &(WGPUBufferDescriptor){
        .usage = WGPUBufferUsage_QueryResolve | WGPUBufferUsage_CopySrc, .size = 256});
    read_times = DeviceCreateBuffer(device, &(WGPUBufferDescriptor){
        .usage = WGPUBufferUsage_MapRead | WGPUBufferUsage_CopyDst, .size = 16});
  }
  WGPUSampler sampler = DeviceCreateSampler(device, &(WGPUSamplerDescriptor){
      .addressModeU = WGPUAddressMode_Repeat, .addressModeV = WGPUAddressMode_Repeat, .addressModeW = WGPUAddressMode_Repeat,
      .magFilter = WGPUFilterMode_Linear, .minFilter = WGPUFilterMode_Linear, .mipmapFilter = WGPUMipmapFilterMode_Linear,
      .lodMaxClamp = 32, .maxAnisotropy = 1});

  WGPUTextureView *views = calloc(squares, sizeof *views);
  WGPUBindGroup *groups = calloc(squares, sizeof *groups);
  for (uint32_t i = 0; i < squares; i++) {
    WGPUTexture t = texture_of(1);
    fill(t, 0, i);
    views[i] = TextureCreateView(t, NULL);
  }
  uint8_t *one = malloc(SIDE * SIDE * 4), *all = malloc(SIDE * SIDE * 4);

  printf("%u textures by slots:\n", slots);
  many_slots(slots, views, sampler, one);

  int across = 1;
  while ((uint32_t)(across * across) < squares) across++;
  printf("%u squares with a texture each:\n", squares);
  WGPUBindGroupLayout single = layout_with(0, WGPUTextureViewDimension_2D);
  WGPURenderPipeline p1 = pipeline(across,
      "@group(0) @binding(0) var image: texture_2d<f32>;\n@group(0) @binding(1) var s: sampler;\n"
      "@fragment fn fs(in: V) -> @location(0) vec4f { return textureSample(image, s, in.uv); }", single, "one by one");
  double from = now_us();
  for (uint32_t i = 0; i < squares; i++) groups[i] = group_of(single, &views[i], 1, 0, sampler);
  printf("  one by one: %u groups made in %.0f us\n", squares, now_us() - from);
  frames("one by one", p1, groups, squares, squares, squares, one);
  uint32_t bad = wrong(one, squares, across);
  printf("  one by one: %s\n", errors ? "FAILED" : bad ? "WRONG PICTURE" : "right");
  bad += layers(squares, across, arrays, sampler, one, all);
  if (!arrays) return printf("no array of them on this card\n%d errors\n", errors), errors || bad;

  // Room for four times as many where an array needn't be full, as an app would have it.
  uint32_t places = can[2] ? room : squares;
  static char rest[512];
  snprintf(rest, sizeof rest,
           "@group(0) @binding(0) var images: binding_array<texture_2d<f32>, %u>;\n@group(0) @binding(1) var s: sampler;\n"
           "@fragment fn fs(in: V) -> @location(0) vec4f { return textureSample(images[in.which], s, in.uv); }", places);
  WGPUBindGroupLayout array = layout_with(places, WGPUTextureViewDimension_2D);
  WGPURenderPipeline p2 = pipeline(across, rest, array, "one array");
  double made[11];
  WGPUBindGroup g = NULL;
  for (int i = 0; i < 11; i++) {
    if (g) BindGroupRelease(g);
    from = now_us();
    g = group_of(array, views, squares, 1, sampler);
    made[i] = now_us() - from;
  }
  qsort(made, 11, sizeof *made, by_size);
  printf("  one array: a group with %u of %u places made in %.0f us (best %.0f)\n", squares, places, made[5], made[0]);
  if (errors) return printf("  one array: FAILED\n"), 1;
  frames("one array, 1 draw call", p2, &g, 1, squares, 1, all);
  uint32_t off = wrong(all, squares, across);
  bad += off;
  int same = !memcmp(one, all, SIDE * SIDE * 4);
  printf("  one array: %s, %s\n", errors ? "FAILED" : off ? "WRONG PICTURE" : "right",
         same ? "the same picture byte for byte" : "ANOTHER PICTURE than one by one");
  frames("one array, 50 draw calls, bound for each", p2, &g, 1, squares, CALLS, all);
  printf("%d errors\n", errors);
  return errors || bad || !same;
}
