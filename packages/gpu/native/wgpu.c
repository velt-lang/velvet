// gpu.h on wgpu-native (v29), whose library is opened at run time: a package can't ship a prebuilt
// library, so nothing is linked at build time.
#include "gpu.h"

#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "functions.h"
#include "os.h"
#include "wgsl.h"

static vgpu_functions w;
static int no_gpu; // `w` is none/'s

#define MAX_TARGETS 8

// First in all that has something of the device: `vgpu_reopen` lets go of it, and leaves the struct to who has it.
typedef struct held {
  struct held *before, *after; // in `holding`; only the UI's thread looks there
  void (*let_go)(void *whole); // again does nothing
} held;
struct vgpu_buffer {
  held held;
  WGPUBuffer buffer;
  uint64_t size; // as asked for, in whole fours; WebGPU's is 4 when this is 0
  int32_t usage, generation;
};
// `view` is what shaders see, `target` what passes draw into: the first level and layer. They are the same
// where there is only one.
struct vgpu_texture {
  held held; // not a frame's
  WGPUTexture texture;
  WGPUTextureView view, target;
  int32_t width, height, format, mip, layer;
  int32_t borrowed; // a surface's frame, or a view of one: `texture` is the surface's to release
  int32_t usage, samples, generation;
  vgpu_texture *before, *after; // a frame's: the frame itself, then every view made of it
};
struct vgpu_read {
  held held;
  WGPUBuffer staging;
  uint64_t size;           // of `staging`
  uint32_t row, padded;    // a texture's rows, without and with the padding the copy has; 0: a buffer
  int32_t done, abandoned; // `done` as `vgpu_read_done` gives it
  int32_t asked;           // times `vgpu_read_done` looked
  char why[128];           // there is no memory
  int32_t generation;
};
struct vgpu_sampler { held held; WGPUSampler sampler; };
struct vgpu_shader { held held; WGPUShaderModule module; WGPUDevice device; };
struct vgpu_pipeline { held held; WGPURenderPipeline render; WGPUComputePipeline compute; };
struct vgpu_bindings { held held; WGPUBindGroup group; };
struct vgpu_surface {
  WGPUSurface surface;       // or else, a ghost's:
  const int32_t *shown;      // NULL: a real window's
  WGPUTexture ghost;
  vgpu_texture frame; // `texture` is NULL when none is acquired
  void *handle;
  int32_t generation, format, vsync, latency, clear; // of `vgpu_surface_configure`; generation 0: not yet
  int32_t stuck; // a frame of a lost device is left in it
  vgpu_surface *before, *after; // in `surfaces`
};

static vgpu_surface *surfaces; // all there are
static void frame_end(vgpu_surface *s, int release);
static int current(vgpu_surface *s);
static void surface_release(vgpu_surface *s);
static void idle_now(void);

static held holding = {&holding, &holding, NULL};
static void hold(void *whole, void (*let_go)(void *)) {
  held *h = whole;
  *h = (held){&holding, holding.after, let_go};
  h->after->before = h;
  holding.after = h;
}
static void unhold(void *whole) {
  held *h = whole;
  if (h->before) h->before->after = h->after;
  if (h->after) h->after->before = h->before;
  h->before = h->after = NULL;
}
static void free_held(void *whole) {
  held *h = whole;
  unhold(h);
  h->let_go(h);
  free(h);
}

static WGPUInstance instance;
static WGPUAdapter adapter;
// Pool threads read it (`on_lost`), and make pipelines on the one their job was ordered from.
static _Atomic(WGPUDevice) device;
static WGPUDevice fresh; // what `on_device` got
static WGPUQueue queue;
static WGPUCommandEncoder encoder;
static WGPURenderPassEncoder pass;
static WGPUComputePassEncoder compute;
static _Thread_local char error[4096]; // of this thread's last failure
static char adapter_name[256], driver_name[256];
static _Atomic int64_t errors;
static _Atomic int lost;
static int32_t generation;
static int32_t encoders; // so far
static int32_t has_clock; // whether passes can be timed
// What is recorded with something of the device before is dropped, and `vgpu_submit` says so.
static int32_t spoilt;
static void clocks_forget(void);
static const WGPUPassTimestampWrites *clocked(WGPUPassTimestampWrites *into, const char *name);
static uint32_t largest; // side of a texture
static uint64_t unsent_bytes; // written or made since the last submit (`unsent`)
static int32_t most_buffers; // storage buffers of a shader
static char lost_why[1024]; // under `losing`
static pthread_mutex_t losing = PTHREAD_MUTEX_INITIALIZER;
// Where the errors of this thread's calls go while it looks for them: wgpu reports an error on the thread,
// and inside the call, that made it.
typedef struct { int hit; char text[4096]; } catcher;
static _Thread_local catcher *catching;

static void fail(const char *what, WGPUStringView why) {
  size_t n = why.data ? (why.length == WGPU_STRLEN ? strlen(why.data) : why.length) : 0;
  snprintf(error, sizeof error, "%s%s%.*s", what, n ? ": " : "", (int)n, n ? why.data : "");
}
static void fail_text(const char *what, const char *why) {
  fail(what, (WGPUStringView){why, why ? strlen(why) : 0});
}
static WGPUStringView view(const char *s) { return (WGPUStringView){s, WGPU_STRLEN}; }

// Whether `v` is none of the first `count` of its kind (names of types.velt), which `vgpu_error` then says.
static int unknown(int32_t v, int32_t count, const char *kind) {
  if (v >= 0 && v < count) return 0;
  snprintf(error, sizeof error, "%d is no %s", v, kind);
  return 1;
}

static void on_error(WGPUDevice const *d, WGPUErrorType type, WGPUStringView message, void *a, void *b) {
  (void)d; (void)type; (void)a; (void)b;
  if (!lost) errors++; // of a lost device: no fault of the program's
  if (catching) {
    if (catching->hit++) return; // the first says why
    snprintf(catching->text, sizeof catching->text, "%.*s", (int)message.length, message.data);
  } else {
    fail("gpu", message);
  }
}
static void lose(const char *why) {
  pthread_mutex_lock(&losing);
  if (!lost) snprintf(lost_why, sizeof lost_why, "%s", why);
  lost = 1;
  pthread_mutex_unlock(&losing);
}
static int gone(void);
static void say_lost(void) {
  pthread_mutex_lock(&losing);
  fail_text("the device is lost", lost_why);
  pthread_mutex_unlock(&losing);
}
// wgpu calls it for every call on a lost device, on the thread that made it.
static void on_lost(WGPUDevice const *d, WGPUDeviceLostReason reason, WGPUStringView message, void *a, void *b) {
  (void)reason; (void)a; (void)b;
  if (catching) catching->hit++;
  if (*d != device) return; // one given up long ago
  char why[sizeof lost_why];
  snprintf(why, sizeof why, "%.*s", (int)message.length, message.data);
  lose(why);
}
// Gives the device up, while wgpu still takes the surfaces' frames back: a frame that is kept keeps its swap chain
// and its device, and Windows gives a window no second one, nor the program a new device.
static void give_up(const char *why) {
  for (vgpu_surface *s = surfaces; s; s = s->after) frame_end(s, current(s));
  lose(why);
  w.DeviceDestroy(device);
}
// Asked before what ends the process on a device that is lost.
static int taken(void) {
  char why[sizeof lost_why];
  if (!lost && !no_gpu && vgpu_os_removed(why, sizeof why)) give_up(why);
  return gone();
}
static int gone(void) {
  if (!lost) return 0;
  say_lost();
  return 1;
}
static void catch_errors(catcher *c) {
  c->hit = 0;
  catching = c;
}
// Whether a call since `catch_errors` failed; `vgpu_error` then says why.
static int caught(catcher *c) {
  catching = NULL;
  if (gone()) return 1;
  if (c->hit) fail_text("gpu", c->text);
  return c->hit;
}
static void on_adapter(WGPURequestAdapterStatus status, WGPUAdapter got, WGPUStringView message, void *a, void *b) {
  (void)a; (void)b;
  if (status == WGPURequestAdapterStatus_Success) adapter = got;
  else fail("no GPU adapter", message);
}
static void on_device(WGPURequestDeviceStatus status, WGPUDevice got, WGPUStringView message, void *a, void *b) {
  (void)a; (void)b;
  if (status == WGPURequestDeviceStatus_Success) fresh = got;
  else fail("no GPU device", message);
}

static int32_t device_new(void) {
  // It is kept for as long as its device, as surfaces are asked by it what they can. It goes before the next is asked
  // for: Windows gives no new device while something of a removed one is held.
  if (adapter) w.AdapterRelease(adapter);
  adapter = NULL;
  fresh = NULL;
  WGPURequestAdapterOptions ao = {.powerPreference = WGPUPowerPreference_HighPerformance};
  w.InstanceRequestAdapter(instance, &ao,
                           (WGPURequestAdapterCallbackInfo){.mode = WGPUCallbackMode_AllowSpontaneous,
                                                            .callback = on_adapter});
  if (!adapter) return 1;
  WGPUAdapterInfo info = {0};
  if (w.AdapterGetInfo(adapter, &info) == WGPUStatus_Success) {
    snprintf(adapter_name, sizeof adapter_name, "%.*s", (int)info.device.length, info.device.data);
    snprintf(driver_name, sizeof driver_name, "%.*s", (int)info.vendor.length, info.vendor.data);
    w.AdapterInfoFreeMembers(info);
  }
  // Not every GPU can filter 32-bit floats; without it such a texture is read with textureLoad.
  static const WGPUFeatureName useful[] = {WGPUFeatureName_Float32Filterable, WGPUFeatureName_TimestampQuery};
  WGPUFeatureName wanted[2];
  size_t n = 0;
  for (size_t i = 0; i < 2; i++) if (w.AdapterHasFeature(adapter, useful[i])) wanted[n++] = useful[i];
  has_clock = n && wanted[n - 1] == WGPUFeatureName_TimestampQuery;
  // WebGPU promises 8 storage buffers to a shader; most GPUs have more, but only for who asks.
  enum { ENOUGH_BUFFERS = 16 };
  WGPULimits has = {0}, ask = WGPU_LIMITS_INIT;
  if (w.AdapterGetLimits(adapter, &has) == WGPUStatus_Success && has.maxStorageBuffersPerShaderStage > 8)
    ask.maxStorageBuffersPerShaderStage =
        has.maxStorageBuffersPerShaderStage < ENOUGH_BUFFERS ? has.maxStorageBuffersPerShaderStage : ENOUGH_BUFFERS;
  // Blocks of 8 and 4 MB to begin with, not 128 and 64: an empty window would hold some 200 MB of the GPU's memory and use one.
  // A library that doesn't know the hint yet passes it by (docs/wgpu-native.md).
  WGPUDeviceExtras small = {.chain = {.sType = (WGPUSType)WGPUSType_DeviceExtras}, .memoryHints = WGPUMemoryHints_MemoryUsage};
  WGPUDeviceDescriptor dd = {.nextInChain = &small.chain, .requiredLimits = &ask, .requiredFeatures = wanted,
                             .requiredFeatureCount = n,
                             .deviceLostCallbackInfo = {.mode = WGPUCallbackMode_AllowSpontaneous, .callback = on_lost},
                             .uncapturedErrorCallbackInfo = {.callback = on_error}};
  w.AdapterRequestDevice(adapter, &dd,
                         (WGPURequestDeviceCallbackInfo){.mode = WGPUCallbackMode_AllowSpontaneous,
                                                         .callback = on_device});
  if (!fresh) return 1;
  queue = w.DeviceGetQueue(fresh);
  WGPULimits limits = {0};
  w.DeviceGetLimits(fresh, &limits);
  largest = limits.maxTextureDimension2D;
  most_buffers = (int32_t)limits.maxStorageBuffersPerShaderStage;
  if (!no_gpu) vgpu_os_watch(adapter_name);
  generation++;
  device = fresh; // before `lost`: `went`
  lost = 0;
  return 0;
}

// With the functions there: the instance and the first device.
static int32_t start(void) {
  WGPUInstanceExtras extras = {.chain = {.sType = (WGPUSType)WGPUSType_InstanceExtras},
                               .backends = vgpu_os_backends()};
  WGPUInstanceDescriptor id = {.nextInChain = &extras.chain};
  instance = w.CreateInstance(&id);
  if (!instance) {
    fail_text("no GPU instance", NULL);
    return 1;
  }
  return device_new();
}
int32_t vgpu_open_none(void) {
  if (device) return 0;
  vgpu_none(&w);
  no_gpu = 1;
  return start();
}
const char *vgpu_calls(void) { return vgpu_none_calls(); }
int32_t vgpu_open(const char *library) {
  if (device) return 0;
  void *lib = vgpu_os_open(library);
  if (!lib) {
    fail_text("cannot load wgpu-native", vgpu_os_why());
    return 1;
  }
#define LOAD(name)                                                     \
  if (!(w.name = (WGPUProc##name)vgpu_os_find(lib, "wgpu" #name))) { \
    fail_text("wgpu-native has no function", "wgpu" #name);            \
    return 1;                                                          \
  }
  FUNCTIONS(LOAD)
#undef LOAD
  // wgpu.h's own have no type for a pointer to them.
  *(void **)&w.DevicePoll = vgpu_os_find(lib, "wgpuDevicePoll");
  *(void **)&w.DeviceGetNativeMetalDevice = vgpu_os_find(lib, "wgpuDeviceGetNativeMetalDevice");
  *(void **)&w.QueueGetTimestampPeriod = vgpu_os_find(lib, "wgpuQueueGetTimestampPeriod");
  if (!w.DevicePoll || !w.DeviceGetNativeMetalDevice || !w.QueueGetTimestampPeriod) {
    fail_text("wgpu-native has no function", "wgpuDevicePoll, …GetNativeMetalDevice or …GetTimestampPeriod");
    return 1;
  }
  return start();
}
const char *vgpu_error(void) { return error; }
int64_t vgpu_error_count(void) { return errors; }
int32_t vgpu_lost(void) { return taken(); }
int32_t vgpu_generation(void) { return generation; }
void vgpu_lose(void) {
  if (lost) return;
  // What was drawn into a frame keeps it, until somebody sees that the GPU is done.
  if (surfaces) idle_now();
  give_up("it was given up");
}
// Lost devices whose work isn't done: it keeps the memory it uses until someone looks whether it is. Only then
// are they released: that waits for the work, for ever if the GPU doesn't answer. Shaders and jobs have a
// reference of their own, as they may still use theirs.
static WGPUDevice left[8];
static _Atomic int32_t jobs_running;
// How often what waits looks before the device counts as lost: 30 s at least, as nothing looks more often
// than every 0.1 ms. Counted, not timed: a Mac that slept meanwhile is no lost device.
enum { PATIENCE = 300000 };
static void look_back(void) {
  for (size_t i = 0; i < sizeof left / sizeof *left; i++) {
    if (!left[i] || !w.DevicePoll(left[i], 0, NULL)) continue;
    w.DeviceRelease(left[i]);
    left[i] = NULL;
  }
}
static void leave(WGPUDevice d) {
  look_back();
  for (size_t i = 0; i < sizeof left / sizeof *left; i++) {
    if (left[i]) continue;
    left[i] = d;
    return;
  }
}
static void let_go_of_all(void) {
  for (held *h = holding.after, *after; h != &holding; h = after) {
    after = h->after; // a read may be gone then
    h->let_go(h);
  }
}
int32_t vgpu_reopen(void) {
  if (!taken()) return 0;
  if (device) w.DeviceDestroy(device);
  clocks_forget();
  // What was recorded keeps all it uses.
  if (pass) w.RenderPassEncoderRelease(pass);
  if (compute) w.ComputePassEncoderRelease(compute);
  if (encoder) w.CommandEncoderRelease(encoder);
  pass = NULL;
  compute = NULL;
  encoder = NULL;
  spoilt = 0;
  unsent_bytes = 0; // what waited goes with its device
  // Of a device that Windows took away nothing may be left, or there is no new one.
  let_go_of_all();
  for (vgpu_surface *s = surfaces; s; s = s->after) {
    frame_end(s, 0); // one that was held when the device was lost
    if (s->ghost) w.TextureRelease(s->ghost);
    s->ghost = NULL;
    if (!s->surface || !vgpu_os_one_surface()) continue;
    surface_release(s);
    s->surface = NULL;
  }
  if (queue) w.QueueRelease(queue); // it keeps its device
  WGPUDevice old = device;
  queue = NULL;
  device = NULL;
  if (old) leave(old);
  char why[8];
  int32_t removed = !no_gpu && vgpu_os_removed(why, sizeof why);
  if (!no_gpu) vgpu_os_watch(NULL);
  if (removed) {
    // Threads that make a pipeline have it too, for as long as that takes; then what they made can go.
    for (int32_t i = 0; jobs_running && i < PATIENCE; i++) vgpu_os_nap();
    let_go_of_all(); // now those too
    look_back();
  }
  return device_new(); // without one the old is lost still, and the next try may work
}
const char *vgpu_adapter_name(void) { return adapter_name; }
int64_t vgpu_memory(void) {
  look_back();
  if (!w.DeviceGetNativeMetalDevice) return vgpu_none_memory();
  return device ? vgpu_os_memory(w.DeviceGetNativeMetalDevice(device)) : 0;
}

static const struct { WGPUTextureFormat format; uint32_t bytes; } formats[] = {
    [VGPU_FORMAT_NONE] = {WGPUTextureFormat_Undefined, 0},
    [VGPU_FORMAT_BGRA8] = {WGPUTextureFormat_BGRA8Unorm, 4},
    [VGPU_FORMAT_RGBA8] = {WGPUTextureFormat_RGBA8Unorm, 4},
    [VGPU_FORMAT_R8] = {WGPUTextureFormat_R8Unorm, 1},
    [VGPU_FORMAT_RGBA16F] = {WGPUTextureFormat_RGBA16Float, 8},
    [VGPU_FORMAT_DEPTH32F] = {WGPUTextureFormat_Depth32Float, 4},
    [VGPU_FORMAT_BGRA8_SRGB] = {WGPUTextureFormat_BGRA8UnormSrgb, 4},
    [VGPU_FORMAT_RGBA8_SRGB] = {WGPUTextureFormat_RGBA8UnormSrgb, 4},
    [VGPU_FORMAT_R16F] = {WGPUTextureFormat_R16Float, 2},
    [VGPU_FORMAT_RG16F] = {WGPUTextureFormat_RG16Float, 4},
    [VGPU_FORMAT_R32F] = {WGPUTextureFormat_R32Float, 4},
    [VGPU_FORMAT_RG32F] = {WGPUTextureFormat_RG32Float, 8},
    [VGPU_FORMAT_RGBA32F] = {WGPUTextureFormat_RGBA32Float, 16},
    [VGPU_FORMAT_DEPTH24_STENCIL8] = {WGPUTextureFormat_Depth24PlusStencil8, 0}}; // no layout anyone may read
enum { FORMATS = sizeof formats / sizeof *formats, SHAPES = VGPU_SHAPE_CUBE + 1, BLENDS = VGPU_BLEND_MULTIPLY + 1,
       COMPARES = VGPU_COMPARE_NEVER + 1, STENCILS = VGPU_STENCIL_DECREMENT_WRAP + 1, CULLS = VGPU_CULL_FRONT + 1 };
static WGPUTextureFormat format_of(int32_t f) { return formats[f].format; }

static char next_name[64];
// Cut between two characters: half a one ends the process.
void vgpu_name(const char *name) {
  size_t n = strlen(name);
  if (n >= sizeof next_name) {
    n = sizeof next_name - 1;
    while (n && ((unsigned char)name[n] & 0xC0) == 0x80) n--;
  }
  memcpy(next_name, name, n);
  next_name[n] = 0;
}
// The name given for what is made now, once. Good until the next one is given.
static WGPUStringView named(void) {
  static char now[sizeof next_name];
  memcpy(now, next_name, sizeof now);
  next_name[0] = 0;
  return view(now);
}

static int of_before(const void *it) {
  if (it) return 0;
  fail_text("it was the device's before this one", NULL);
  return 1;
}
static int spoils(const void *it) {
  if (!of_before(it)) return 0;
  if (!lost) errors++;
  return spoilt = 1;
}
static WGPUCommandEncoder recording(void) {
  if (!encoder) {
    encoder = w.DeviceCreateCommandEncoder(device, NULL);
    encoders++;
  }
  return encoder;
}
int32_t vgpu_recording(void) { return encoder ? encoders : 0; }
static int in_pass(void) {
  if (!pass && !compute) return 0;
  fail_text("a pass is open: end it first", NULL);
  return 1;
}

// What is written waits for the next submit, with a copy of it and the whole buffer or texture it goes to, though that
// was freed: a program that paints and never draws would fill the memory. So once this much waits it is sent off, and
// what the GPU is done with is let go. No order changes by it, not in the middle of a pass either: what is being
// recorded is submitted later in any case, and all that was written until then comes before it.
// Nothing that was recorded goes with it, as it submits no commands: so it may fall inside a frame or a pass.
// (What is made counts though nothing may be written to it: an empty submit costs next to nothing.)
// 1: the device was lost meanwhile, and nothing is to be made or written.
enum { MOST_UNSENT = 64 << 20 };
static int unsent(uint64_t bytes) {
  if (unsent_bytes && unsent_bytes + bytes > MOST_UNSENT) {
    if (taken()) return 1;
    w.QueueSubmit(queue, 0, NULL);
    w.DevicePoll(device, 0, NULL);
    unsent_bytes = 0;
  }
  unsent_bytes += bytes;
  return 0;
}
int64_t vgpu_unsent(void) { return (int64_t)unsent_bytes; }

int32_t vgpu_most_buffers(void) { return most_buffers; }
static void buffer_let_go(void *whole) {
  vgpu_buffer *b = whole;
  if (b->buffer) w.BufferRelease(b->buffer);
  b->buffer = NULL;
}
vgpu_buffer *vgpu_buffer_new(uint64_t size, int32_t usage) {
  WGPUBufferUsage u = WGPUBufferUsage_CopyDst;
  if (usage & VGPU_BUFFER_STORAGE) u |= WGPUBufferUsage_Storage;
  if (usage & VGPU_BUFFER_UNIFORM) u |= WGPUBufferUsage_Uniform;
  if (usage & VGPU_BUFFER_INDEX) u |= WGPUBufferUsage_Index;
  if (usage & VGPU_BUFFER_READ) u |= WGPUBufferUsage_CopySrc;
  if (usage & VGPU_BUFFER_INDIRECT) u |= WGPUBufferUsage_Indirect;
  size = (size + 3) & ~3ull;
  WGPUBufferDescriptor d = {.label = named(), .usage = u, .size = size ? size : 4}; // with none, wgpu ends the process where it is used
  if (taken() || unsent(size)) return NULL;
  catcher c;
  catch_errors(&c);
  WGPUBuffer b = w.DeviceCreateBuffer(device, &d);
  if (caught(&c)) {
    if (b) w.BufferRelease(b);
    return NULL;
  }
  vgpu_buffer *out = malloc(sizeof *out);
  *out = (vgpu_buffer){.buffer = b, .size = size, .usage = usage, .generation = generation};
  hold(out, buffer_let_go);
  return out;
}
int32_t vgpu_buffer_write_from(vgpu_buffer *b, uint64_t offset, const void *data, uint64_t skip, uint64_t size) {
  if (!size) return 0;
  if (gone() || of_before(b->buffer)) return 1;
  if (unsent(size)) return 1; // a copy of `data`
  catcher c;
  catch_errors(&c);
  w.QueueWriteBuffer(queue, b->buffer, offset, (const char *)data + skip, size);
  return caught(&c);
}
void vgpu_buffer_write(vgpu_buffer *b, uint64_t offset, const void *data, uint64_t size) {
  vgpu_buffer_write_from(b, offset, data, 0, size);
}
void vgpu_buffer_free(vgpu_buffer *b) { free_held(b); }

static WGPUTextureView view_of(WGPUTexture t, int32_t format, int32_t shape, int32_t mip, int32_t mips, int32_t layer,
                               int32_t layers, int all) {
  WGPUTextureViewDescriptor d = {
      .dimension = shape == VGPU_SHAPE_CUBE    ? (layers > 6 ? WGPUTextureViewDimension_CubeArray : WGPUTextureViewDimension_Cube)
                   : shape == VGPU_SHAPE_ARRAY ? WGPUTextureViewDimension_2DArray
                                               : WGPUTextureViewDimension_2D,
      .baseMipLevel = (uint32_t)mip, .mipLevelCount = (uint32_t)mips, .baseArrayLayer = (uint32_t)layer,
      .arrayLayerCount = (uint32_t)layers,
      // A shader sees the depth alone, a pass both.
      .aspect = !all && format == VGPU_FORMAT_DEPTH24_STENCIL8 ? WGPUTextureAspect_DepthOnly : WGPUTextureAspect_All};
  return w.TextureCreateView(t, &d);
}
// `t`, all but its views filled in, of `width` by `height` at level 0. Takes the caller's reference of its
// texture, unless it is borrowed.
static void texture_let_go(void *whole);
static vgpu_texture *wrap(vgpu_texture t, int32_t width, int32_t height, int32_t shape, int32_t mips, int32_t layers) {
  catcher c;
  catch_errors(&c);
  t.view = view_of(t.texture, t.format, shape, t.mip, mips, t.layer, layers, 0);
  int same = shape == VGPU_SHAPE_FLAT && mips == 1 && t.format != VGPU_FORMAT_DEPTH24_STENCIL8;
  t.target = same ? t.view : view_of(t.texture, t.format, VGPU_SHAPE_FLAT, t.mip, 1, t.layer, 1, 1);
  t.width = width >> t.mip > 1 ? width >> t.mip : 1;
  t.height = height >> t.mip > 1 ? height >> t.mip : 1;
  vgpu_texture *out = malloc(sizeof *out);
  *out = t;
  hold(out, texture_let_go);
  if (caught(&c)) {
    vgpu_texture_free(out);
    return NULL;
  }
  return out;
}
// About so many, for `unsent`; 0 for sizes that are refused.
static uint64_t bytes_of(const vgpu_texture_desc *p) {
  if (p->width < 1 || p->height < 1 || p->layers < 1 || p->samples < 1) return 0;
  if ((uint32_t)p->width > largest || (uint32_t)p->height > largest) return 0;
  uint32_t pixel = formats[p->format].bytes ? formats[p->format].bytes : 4;
  uint64_t one = (uint64_t)p->width * (uint64_t)p->height * (uint64_t)p->layers * (uint64_t)p->samples * pixel;
  return p->mips > 1 ? one + one / 3 : one;
}
vgpu_texture *vgpu_texture_new(const vgpu_texture_desc *p) {
  WGPUStringView name = named(); // also of what isn't made: it is not the next one's
  if (unknown(p->format, FORMATS, "Format") || unknown(p->shape, SHAPES, "Shape")) return NULL;
  if (p->format == VGPU_FORMAT_NONE) {
    fail_text("0 is no Format a texture can have", NULL);
    return NULL;
  }
  WGPUTextureUsage u = 0;
  if (p->usage & VGPU_TEXTURE_SAMPLED) u |= WGPUTextureUsage_TextureBinding | WGPUTextureUsage_CopyDst;
  if (p->usage & VGPU_TEXTURE_TARGET) u |= WGPUTextureUsage_RenderAttachment;
  if (p->usage & VGPU_TEXTURE_STORAGE) u |= WGPUTextureUsage_StorageBinding;
  if (p->usage & VGPU_TEXTURE_READ) u |= WGPUTextureUsage_CopySrc;
  WGPUTextureDescriptor d = {.label = name, .usage = u, .dimension = WGPUTextureDimension_2D,
                             .size = {(uint32_t)p->width, (uint32_t)p->height, (uint32_t)p->layers},
                             .format = format_of(p->format), .mipLevelCount = (uint32_t)p->mips,
                             .sampleCount = (uint32_t)p->samples};
  if (taken() || unsent(bytes_of(p))) return NULL;
  catcher c;
  catch_errors(&c);
  WGPUTexture t = w.DeviceCreateTexture(device, &d);
  if (caught(&c)) {
    if (t) w.TextureRelease(t);
    return NULL;
  }
  vgpu_texture made = {.texture = t, .format = p->format, .usage = p->usage, .samples = p->samples, .generation = generation};
  return wrap(made, p->width, p->height, p->shape, p->mips, p->layers);
}
vgpu_texture *vgpu_texture_view(vgpu_texture *t, int32_t shape, int32_t mip, int32_t mips, int32_t layer,
                                int32_t layers) {
  if (unknown(shape, SHAPES, "Shape") || gone() || of_before(t->view)) return NULL;
  if (!t->borrowed) w.TextureAddRef(t->texture);
  vgpu_texture part = *t;
  part.mip += mip;
  part.layer += layer;
  part.before = part.after = NULL;
  vgpu_texture *v = wrap(part, t->width << t->mip, t->height << t->mip, shape, mips, layers);
  if (v) {
    v->width = t->width >> mip > 1 ? t->width >> mip : 1;
    v->height = t->height >> mip > 1 ? t->height >> mip : 1;
    if (t->borrowed) {
      v->before = t;
      v->after = t->after;
      if (v->after) v->after->before = v;
      t->after = v;
    }
  }
  return v;
}
static WGPUTexelCopyTextureInfo first_of(vgpu_texture *t, int32_t x, int32_t y) {
  return (WGPUTexelCopyTextureInfo){.texture = t->texture, .mipLevel = (uint32_t)t->mip,
                                    .origin = {(uint32_t)x, (uint32_t)y, (uint32_t)t->layer},
                                    .aspect = WGPUTextureAspect_All};
}
int32_t vgpu_texture_write(vgpu_texture *t, int32_t x, int32_t y, int32_t width, int32_t height, const void *data,
                           int32_t bytes_per_row) {
  if (!formats[t->format].bytes) {
    fail_text("this format can't be written", NULL);
    return 1;
  }
  if (gone() || of_before(t->view)) return 1;
  if (unsent((uint64_t)bytes_per_row * (uint64_t)height)) return 1;
  WGPUTexelCopyTextureInfo to = first_of(t, x, y);
  WGPUTexelCopyBufferLayout layout = {.bytesPerRow = (uint32_t)bytes_per_row, .rowsPerImage = (uint32_t)height};
  WGPUExtent3D size = {(uint32_t)width, (uint32_t)height, 1};
  catcher c;
  catch_errors(&c);
  w.QueueWriteTexture(queue, &to, data, (size_t)bytes_per_row * (size_t)height, &layout, &size);
  return caught(&c);
}
int32_t vgpu_texture_write_halves(vgpu_texture *t, int32_t x, int32_t y, int32_t width, int32_t height,
                                  const float *data, uint64_t count) {
  _Float16 *half = malloc(count * sizeof *half);
  for (uint64_t i = 0; i < count; i++) half[i] = (_Float16)data[i];
  int32_t failed = vgpu_texture_write(t, x, y, width, height, half, width * (int32_t)formats[t->format].bytes);
  free(half);
  return failed;
}
// Commands of its own, sent off at once. Among those that are being recorded it would come after all that is written from now
// on, as what is written goes before what is submitted, and would take that away again. (A pass may be open.)
int32_t vgpu_texture_write_texture(vgpu_texture *to, vgpu_texture *from) {
  if (gone() || of_before(from->view) || of_before(to->view)) return 1;
  const char *why = from->texture == to->texture ? "a texture can't be copied into itself"
                    : from->format != to->format ? "a texture is copied into one of its own format only"
                    : from->width > to->width || from->height > to->height ? "the texture is larger than the one it is copied into"
                    : from->samples > 1 || to->samples > 1 ? "a texture of several samples can't be copied"
                    : !(from->usage & VGPU_TEXTURE_READ) ? "the texture that is copied is not for TextureUse.Read"
                    : !(to->usage & VGPU_TEXTURE_SAMPLED) ? "the texture that is copied into is not for TextureUse.Sampled"
                                                          : NULL;
  if (why) {
    fail_text(why, NULL);
    return 1;
  }
  WGPUTexelCopyTextureInfo a = first_of(from, 0, 0), b = first_of(to, 0, 0);
  WGPUExtent3D size = {(uint32_t)from->width, (uint32_t)from->height, 1};
  catcher c;
  catch_errors(&c);
  WGPUCommandEncoder e = w.DeviceCreateCommandEncoder(device, NULL);
  w.CommandEncoderCopyTextureToTexture(e, &a, &b, &size);
  WGPUCommandBuffer all = w.CommandEncoderFinish(e, NULL);
  w.CommandEncoderRelease(e);
  int bad = caught(&c); // an invalid one ends the process in QueueSubmit
  if (!bad) {
    // (Not one of `submits`, which stand for what was recorded.)
    w.QueueSubmit(queue, 1, &all);
    unsent_bytes = 0; // what was written until now went before it
  }
  w.CommandBufferRelease(all);
  return bad;
}
static void views_free(vgpu_texture *t) {
  if (t->target != t->view) w.TextureViewRelease(t->target);
  if (t->view) w.TextureViewRelease(t->view);
  t->view = t->target = NULL;
}
static void texture_let_go(void *whole) {
  vgpu_texture *t = whole;
  views_free(t);
  if (!t->borrowed && t->texture) w.TextureRelease(t->texture);
  t->texture = NULL;
}
void vgpu_texture_free(vgpu_texture *t) {
  if (t->before) t->before->after = t->after;
  if (t->after) t->after->before = t->before;
  free_held(t);
}

static void read_let_go(void *whole) {
  vgpu_read *r = whole;
  WGPUBuffer b = r->staging;
  if (!b) return;
  r->staging = NULL;
  if (!r->done) w.BufferUnmap(b); // calls `on_map`, which frees `r` if nobody has it any more
  w.BufferRelease(b);
}
static void forget(vgpu_read *r) {
  unhold(r);
  if (r->staging) w.BufferRelease(r->staging);
  free(r);
}
static void on_map(WGPUMapAsyncStatus status, WGPUStringView message, void *a, void *b) {
  (void)b;
  vgpu_read *r = a;
  snprintf(r->why, sizeof r->why, "%.*s", (int)message.length, message.data ? message.data : "");
  r->done = status == WGPUMapAsyncStatus_Success ? 1 : -1;
  if (r->abandoned) forget(r);
}
static vgpu_read *read_new(uint64_t size) {
  WGPUBufferDescriptor d = {.usage = WGPUBufferUsage_CopyDst | WGPUBufferUsage_MapRead, .size = size};
  WGPUBuffer b = w.DeviceCreateBuffer(device, &d);
  if (!b) return NULL;
  vgpu_read *r = calloc(1, sizeof *r);
  hold(r, read_let_go);
  r->staging = b;
  r->generation = generation;
  r->size = size;
  return r;
}
static void read_map(vgpu_read *r) {
  catcher c;
  catch_errors(&c);
  w.BufferMapAsync(r->staging, WGPUMapMode_Read, 0, r->size,
                   (WGPUBufferMapCallbackInfo){.mode = WGPUCallbackMode_AllowSpontaneous, .callback = on_map,
                                               .userdata1 = r});
  if (caught(&c)) r->done = -1;
}
// After the copy into `r->staging` was recorded; `c` has caught since before that.
static vgpu_read *read_begun(vgpu_read *r, catcher *c) {
  if (caught(c) || vgpu_submit()) {
    forget(r);
    return NULL;
  }
  read_map(r);
  return r;
}
// Whether something can be read, looked at before the copy is recorded: a wrong one would take all that was
// recorded before it along.
static int unreadable(int32_t readable, int32_t made, const char *why) {
  if (in_pass() || gone()) return 1;
  if (made != generation) of_before(NULL);
  else if (!readable) fail_text(why, NULL);
  else return 0;
  return 1;
}
vgpu_read *vgpu_buffer_read_start(vgpu_buffer *b, uint64_t offset, uint64_t size) {
  if (unreadable(b->usage & VGPU_BUFFER_READ, b->generation, "the buffer is not for BufferUse.Read")) return NULL;
  catcher c;
  catch_errors(&c);
  vgpu_read *r = read_new((size + 3) & ~3ull);
  if (c.hit || !r) {
    if (r) forget(r);
    caught(&c);
    return NULL;
  }
  w.CommandEncoderCopyBufferToBuffer(recording(), b->buffer, offset, r->staging, 0, r->size);
  return read_begun(r, &c);
}
vgpu_read *vgpu_texture_read_start(vgpu_texture *t) {
  uint32_t row = (uint32_t)t->width * formats[t->format].bytes, padded = (row + 255) & ~255u;
  if (!row) {
    fail_text("this format can't be read back", NULL);
    return NULL;
  }
  if (unreadable(t->usage & VGPU_TEXTURE_READ, t->generation, "the texture is not for TextureUse.Read")) return NULL;
  if (t->samples > 1) {
    fail_text("several samples can't be read: resolve them into another texture", NULL);
    return NULL;
  }
  catcher c;
  catch_errors(&c);
  vgpu_read *r = read_new((uint64_t)padded * (uint64_t)t->height);
  if (c.hit || !r) {
    if (r) forget(r);
    caught(&c);
    return NULL;
  }
  r->row = row;
  r->padded = padded;
  WGPUTexelCopyTextureInfo from = first_of(t, 0, 0);
  WGPUTexelCopyBufferInfo to = {.layout = {.bytesPerRow = padded, .rowsPerImage = (uint32_t)t->height},
                                .buffer = r->staging};
  WGPUExtent3D extent = {(uint32_t)t->width, (uint32_t)t->height, 1};
  w.CommandEncoderCopyTextureToBuffer(recording(), &from, &to, &extent);
  return read_begun(r, &c);
}
static void impatient(int32_t times) {
  if (times > PATIENCE) lose("the GPU doesn't answer");
}
int32_t vgpu_read_done(vgpu_read *r) {
  if (taken() || r->generation != generation) {
    say_lost();
    return -1;
  }
  if (!r->done) {
    impatient(++r->asked);
    w.DevicePoll(device, 0, NULL);
  }
  if (r->done < 0) fail_text("the GPU did not give the memory", r->why);
  return r->done;
}
// Not by wgpu's own waiting poll: that one holds a lock every submit needs, and for a command buffer the GPU
// gave up on it waits for ever.
int32_t vgpu_read_wait(vgpu_read *r) {
  int32_t done;
  while (!(done = vgpu_read_done(r))) vgpu_os_nap();
  return done;
}
int32_t vgpu_read_take(vgpu_read *r, void *into, uint64_t size) {
  if (vgpu_read_done(r) <= 0) return 1;
  const uint8_t *p = w.BufferGetConstMappedRange(r->staging, 0, r->size);
  if (!r->row) {
    memcpy(into, p, size < r->size ? size : r->size);
  } else {
    for (uint64_t y = 0; y < size / r->row && y < r->size / r->padded; y++) {
      memcpy((uint8_t *)into + y * r->row, p + y * r->padded, r->row);
    }
  }
  w.BufferUnmap(r->staging);
  return 0;
}
int32_t vgpu_read_take_halves(vgpu_read *r, float *into, uint64_t count) {
  // Read into the second half of `into` and widened from the front: no value is written before it is read.
  _Float16 *half = (_Float16 *)into + count;
  if (vgpu_read_take(r, half, count * sizeof *half)) return 1;
  for (uint64_t i = 0; i < count; i++) into[i] = (float)half[i];
  return 0;
}
void vgpu_read_free(vgpu_read *r) {
  // Still being read: that makes wgpu call `on_map`, now or (a lost device) at a later poll, or never.
  if (!r->done && r->staging) w.BufferUnmap(r->staging);
  if (r->done) forget(r);
  else r->abandoned = 1;
}

static WGPUCompareFunction compare_of(int32_t c) {
  switch (c) {
    case VGPU_COMPARE_LESS: return WGPUCompareFunction_Less;
    case VGPU_COMPARE_LESS_EQUAL: return WGPUCompareFunction_LessEqual;
    case VGPU_COMPARE_GREATER: return WGPUCompareFunction_Greater;
    case VGPU_COMPARE_GREATER_EQUAL: return WGPUCompareFunction_GreaterEqual;
    case VGPU_COMPARE_EQUAL: return WGPUCompareFunction_Equal;
    case VGPU_COMPARE_NOT_EQUAL: return WGPUCompareFunction_NotEqual;
    case VGPU_COMPARE_NEVER: return WGPUCompareFunction_Never;
  }
  return WGPUCompareFunction_Always;
}

static void sampler_let_go(void *whole) {
  vgpu_sampler *s = whole;
  if (s->sampler) w.SamplerRelease(s->sampler);
  s->sampler = NULL;
}
vgpu_sampler *vgpu_sampler_new(const vgpu_sampler_desc *p) {
  if (p->anisotropy < 1 || p->anisotropy > 16) {
    snprintf(error, sizeof error, "anisotropy %d: 1 to 16", p->anisotropy);
    return NULL;
  }
  WGPUFilterMode f = p->linear ? WGPUFilterMode_Linear : WGPUFilterMode_Nearest;
  WGPUAddressMode a = p->mirror   ? WGPUAddressMode_MirrorRepeat
                      : p->repeat ? WGPUAddressMode_Repeat
                                  : WGPUAddressMode_ClampToEdge;
  WGPUSamplerDescriptor d = {
      .addressModeU = a, .addressModeV = a, .addressModeW = a, .magFilter = f, .minFilter = f,
      .mipmapFilter = p->smooth_mips ? WGPUMipmapFilterMode_Linear : WGPUMipmapFilterMode_Nearest, .lodMaxClamp = 32,
      .compare = p->compare ? compare_of(p->compare - 1) : WGPUCompareFunction_Undefined,
      .maxAnisotropy = (uint16_t)p->anisotropy};
  if (taken()) return NULL;
  catcher c;
  catch_errors(&c);
  WGPUSampler s = w.DeviceCreateSampler(device, &d);
  if (caught(&c)) {
    if (s) w.SamplerRelease(s);
    return NULL;
  }
  vgpu_sampler *out = malloc(sizeof *out);
  out->sampler = s;
  hold(out, sampler_let_go);
  return out;
}
void vgpu_sampler_free(vgpu_sampler *s) { free_held(s); }

static void shader_let_go(void *whole) {
  vgpu_shader *s = whole;
  if (!s->module) return;
  w.ShaderModuleRelease(s->module);
  w.DeviceRelease(s->device);
  s->module = NULL;
}
// On any thread.
static vgpu_shader *shader_on(WGPUDevice on, const char *wgsl, uint64_t length) {
  int32_t line, column;
  if (wgsl_deep(wgsl, length, &line, &column)) { // naga would run out of stack, which ends the process
    snprintf(error, sizeof error, "Shader '' parsing error: nested too deeply\n  \u250c\u2500 wgsl:%d:%d\n", line, column);
    return NULL;
  }
  WGPUShaderSourceWGSL src = {.chain = {.sType = WGPUSType_ShaderSourceWGSL}, .code = {wgsl, length}};
  WGPUShaderModuleDescriptor d = {.nextInChain = &src.chain};
  catcher c;
  catch_errors(&c);
  WGPUShaderModule m = w.DeviceCreateShaderModule(on, &d);
  if (caught(&c)) {
    if (m) w.ShaderModuleRelease(m);
    return NULL;
  }
  vgpu_shader *out = calloc(1, sizeof *out);
  out->held.let_go = shader_let_go;
  out->module = m;
  out->device = on;
  w.DeviceAddRef(on);
  return out;
}
vgpu_shader *vgpu_shader_new(const char *wgsl, uint64_t length) {
  vgpu_shader *s = taken() ? NULL : shader_on(device, wgsl, length);
  if (s) hold(s, shader_let_go);
  return s;
}
void vgpu_shader_free(vgpu_shader *s) { free_held(s); }

static WGPUBlendComponent component(WGPUBlendFactor from, WGPUBlendFactor to) {
  return (WGPUBlendComponent){WGPUBlendOperation_Add, from, to};
}

static WGPUStencilFaceState face_of(const vgpu_stencil *f) {
  static const WGPUStencilOperation ops[] = {
      [VGPU_STENCIL_KEEP] = WGPUStencilOperation_Keep, [VGPU_STENCIL_ZERO] = WGPUStencilOperation_Zero,
      [VGPU_STENCIL_REPLACE] = WGPUStencilOperation_Replace, [VGPU_STENCIL_INVERT] = WGPUStencilOperation_Invert,
      [VGPU_STENCIL_INCREMENT] = WGPUStencilOperation_IncrementClamp,
      [VGPU_STENCIL_DECREMENT] = WGPUStencilOperation_DecrementClamp,
      [VGPU_STENCIL_INCREMENT_WRAP] = WGPUStencilOperation_IncrementWrap,
      [VGPU_STENCIL_DECREMENT_WRAP] = WGPUStencilOperation_DecrementWrap};
  return (WGPUStencilFaceState){compare_of(f->compare), ops[f->fail], ops[f->depth_fail], ops[f->pass]};
}

static int unknown_face(const vgpu_stencil *f) {
  return unknown(f->compare, COMPARES, "Compare") || unknown(f->fail, STENCILS, "StencilOp") ||
         unknown(f->depth_fail, STENCILS, "StencilOp") || unknown(f->pass, STENCILS, "StencilOp");
}

static void pipeline_let_go(void *whole) {
  vgpu_pipeline *p = whole;
  if (p->render) w.RenderPipelineRelease(p->render);
  if (p->compute) w.ComputePipelineRelease(p->compute);
  p->render = NULL;
  p->compute = NULL;
}
// For the UI's thread, of what any thread made.
static vgpu_pipeline *pipeline_held(vgpu_pipeline *p) {
  if (p) hold(p, pipeline_let_go);
  return p;
}
static vgpu_pipeline *render_pipeline(vgpu_shader *s, const char *vertex, const char *fragment,
                                      const vgpu_pipeline_desc *p, const vgpu_target *targets, int32_t count,
                                      const char *name) {
  for (int32_t i = 0; i < count; i++) {
    if (unknown(targets[i].format, FORMATS, "Format") || unknown(targets[i].blend, BLENDS, "Blend")) return NULL;
  }
  if (unknown(p->depth_format, FORMATS, "Format") || unknown(p->depth_compare, COMPARES, "Compare") ||
      unknown(p->cull, CULLS, "Cull") || unknown_face(&p->front) || unknown_face(&p->back)) {
    return NULL;
  }
  WGPUBlendComponent over = component(WGPUBlendFactor_One, WGPUBlendFactor_OneMinusSrcAlpha);
  WGPUBlendComponent add = component(WGPUBlendFactor_One, WGPUBlendFactor_One);
  WGPUBlendState blends[] = {{over, over}, {over, over}, {add, add},
                             {component(WGPUBlendFactor_Dst, WGPUBlendFactor_OneMinusSrcAlpha), over}};
  WGPUColorTargetState colors[MAX_TARGETS];
  for (int32_t i = 0; i < count; i++) {
    colors[i] = (WGPUColorTargetState){.format = format_of(targets[i].format),
                                       .blend = targets[i].blend ? &blends[targets[i].blend] : NULL,
                                       .writeMask = targets[i].write ? WGPUColorWriteMask_All : WGPUColorWriteMask_None};
  }
  WGPUFragmentState fs = {.module = s->module, .entryPoint = view(fragment), .targetCount = (size_t)count,
                          .targets = colors};
  WGPUDepthStencilState ds = {.format = format_of(p->depth_format),
                              .depthWriteEnabled = p->depth_write ? WGPUOptionalBool_True : WGPUOptionalBool_False,
                              .depthCompare = compare_of(p->depth_compare), .stencilFront = face_of(&p->front),
                              .stencilBack = face_of(&p->back), .stencilReadMask = p->stencil_read,
                              .stencilWriteMask = p->stencil_write, .depthBias = p->depth_bias,
                              .depthBiasSlopeScale = p->depth_bias_slope};
  WGPURenderPipelineDescriptor d = {
      .label = view(name),
      .vertex = {.module = s->module, .entryPoint = view(vertex)},
      .primitive = {.topology = p->strip ? WGPUPrimitiveTopology_TriangleStrip : WGPUPrimitiveTopology_TriangleList,
                    .frontFace = WGPUFrontFace_CCW,
                    .cullMode = p->cull == VGPU_CULL_BACK    ? WGPUCullMode_Back
                                : p->cull == VGPU_CULL_FRONT ? WGPUCullMode_Front
                                                             : WGPUCullMode_None},
      .depthStencil = p->depth_format ? &ds : NULL,
      .multisample = {.count = (uint32_t)p->samples, .mask = 0xffffffff},
      .fragment = count || fragment[0] ? &fs : NULL};
  catcher c;
  catch_errors(&c);
  WGPURenderPipeline r = w.DeviceCreateRenderPipeline(s->device, &d);
  if (caught(&c)) {
    if (r) w.RenderPipelineRelease(r);
    return NULL;
  }
  vgpu_pipeline *out = calloc(1, sizeof *out);
  out->held.let_go = pipeline_let_go;
  out->render = r;
  return out;
}
vgpu_pipeline *vgpu_pipeline_new(vgpu_shader *s, const char *vertex, const char *fragment,
                                 const vgpu_pipeline_desc *p) {
  vgpu_target t = {p->color_format, p->blend, 1};
  if (of_before(s->module)) return NULL;
  return pipeline_held(render_pipeline(s, vertex, fragment, p, &t, p->color_format ? 1 : 0, ""));
}
static vgpu_pipeline *compute_pipeline(vgpu_shader *s, const char *entry, const char *name) {
  WGPUComputePipelineDescriptor d = {.label = view(name), .compute = {.module = s->module, .entryPoint = view(entry)}};
  catcher c;
  catch_errors(&c);
  WGPUComputePipeline p = w.DeviceCreateComputePipeline(s->device, &d);
  if (caught(&c)) {
    if (p) w.ComputePipelineRelease(p);
    return NULL;
  }
  vgpu_pipeline *out = calloc(1, sizeof *out);
  out->held.let_go = pipeline_let_go;
  out->compute = p;
  return out;
}

vgpu_pipeline *vgpu_compute_new(vgpu_shader *s, const char *entry) {
  return of_before(s->module) ? NULL : pipeline_held(compute_pipeline(s, entry, ""));
}

enum { ORDERED, RUNNING, RAN };
struct vgpu_job {
  held held;
  _Atomic int state;
  char name[sizeof next_name];
  char *wgsl, *vertex, *fragment; // no `fragment`: `vertex` computes
  uint64_t length;
  vgpu_pipeline_desc desc;
  vgpu_target targets[MAX_TARGETS];
  int32_t count;
  WGPUDevice device; // the one it was ordered from, with a reference: good on any thread, also when it is lost
  vgpu_pipeline *made;
  char error[sizeof error];
};
static void job_let_go(void *whole) {
  vgpu_job *j = whole;
  int was = ORDERED;
  // One that runs is let go of when it ran.
  if ((!atomic_compare_exchange_strong(&j->state, &was, RAN) && was == RUNNING) || !j->device) return;
  if (j->made) free_held(j->made);
  j->made = NULL;
  w.DeviceRelease(j->device);
  j->device = NULL;
}
static vgpu_job *job(const char *wgsl, uint64_t length, const char *vertex) {
  vgpu_job *j = calloc(1, sizeof *j);
  j->wgsl = malloc(length + 1);
  memcpy(j->wgsl, wgsl, length);
  j->length = length;
  hold(j, job_let_go);
  j->device = device;
  if (j->device) w.DeviceAddRef(j->device);
  j->vertex = strdup(vertex);
  snprintf(j->name, sizeof j->name, "%s", named().data);
  return j;
}
vgpu_job *vgpu_job_render(const char *wgsl, uint64_t length, const char *vertex, const char *fragment,
                          const vgpu_pipeline_desc *desc, const vgpu_target *targets, int32_t count) {
  if (count > MAX_TARGETS) {
    named();
    fail_text("more than 8 colour targets", NULL);
    return NULL;
  }
  vgpu_job *j = job(wgsl, length, vertex);
  j->fragment = strdup(fragment);
  j->desc = *desc;
  if (count) {
    memcpy(j->targets, targets, (size_t)count * sizeof *targets);
    j->count = count;
  } else if (desc->color_format) {
    j->targets[0] = (vgpu_target){desc->color_format, desc->blend, 1};
    j->count = 1;
  }
  return j;
}
vgpu_job *vgpu_job_compute(const char *wgsl, uint64_t length, const char *entry) { return job(wgsl, length, entry); }
// Whether the job's device was lost at any time: then it is lost still, or another took its place.
static int went(const vgpu_job *j) { return lost || j->device != device; }
int32_t vgpu_job_run(vgpu_job *j) {
  int was = ORDERED;
  jobs_running++;
  if (!atomic_compare_exchange_strong(&j->state, &was, RUNNING) || !j->device) {
    j->state = RAN;
    jobs_running--;
    snprintf(j->error, sizeof j->error, "the device is lost");
    return 3;
  }
  vgpu_shader *s = shader_on(j->device, j->wgsl, j->length);
  if (s) {
    j->made = j->fragment ? render_pipeline(s, j->vertex, j->fragment, &j->desc, j->targets, j->count, j->name)
                          : compute_pipeline(s, j->vertex, j->name);
    vgpu_shader_free(s);
  }
  if (!j->made) memcpy(j->error, error, sizeof error); // this thread's, which the job's owner can't see
  int32_t state = j->made ? 0 : went(j) ? 3 : s ? 2 : 1;
  j->state = RAN;
  jobs_running--; // the last that touches the device
  return state;
}
const char *vgpu_job_error(vgpu_job *j) { return j->error; }
vgpu_pipeline *vgpu_job_take(vgpu_job *j) {
  vgpu_pipeline *made = went(j) ? NULL : pipeline_held(j->made); // else the device went while it was made
  if (made) j->made = NULL;
  unhold(j);
  job_let_go(j);
  free(j->wgsl);
  free(j->vertex);
  free(j->fragment);
  free(j);
  return made;
}
void vgpu_pipeline_free(vgpu_pipeline *p) { free_held(p); }

static void bindings_let_go(void *whole) {
  vgpu_bindings *b = whole;
  if (b->group) w.BindGroupRelease(b->group);
  b->group = NULL;
}
vgpu_bindings *vgpu_bindings_new(vgpu_pipeline *p, int32_t group, const vgpu_binding *entries, int32_t count) {
  enum { MOST_BINDINGS = 16 };
  WGPUBindGroupEntry e[MOST_BINDINGS];
  if (count > MOST_BINDINGS) {
    fail_text("more than 16 bindings in a group", NULL);
    return NULL;
  }
  if (gone() || of_before(p->render ? (void *)p->render : (void *)p->compute)) return NULL;
  memset(e, 0, sizeof e);
  for (int32_t i = 0; i < count; i++) {
    e[i].binding = (uint32_t)entries[i].slot;
    if (entries[i].kind == VGPU_BIND_BUFFER) {
      vgpu_buffer *b = entries[i].resource;
      if (of_before(b->buffer)) return NULL;
      if (!b->size) {
        snprintf(error, sizeof error, "@binding(%d) is an empty buffer: a shader can't have one", entries[i].slot);
        return NULL;
      }
      e[i].buffer = b->buffer;
      e[i].offset = entries[i].offset;
      e[i].size = entries[i].size ? entries[i].size : b->size - entries[i].offset;
    } else if (entries[i].kind == VGPU_BIND_TEXTURE) {
      if (of_before(e[i].textureView = ((vgpu_texture *)entries[i].resource)->view)) return NULL;
    } else {
      if (of_before(e[i].sampler = ((vgpu_sampler *)entries[i].resource)->sampler)) return NULL;
    }
  }
  catcher c;
  catch_errors(&c);
  WGPUBindGroupLayout layout = p->render ? w.RenderPipelineGetBindGroupLayout(p->render, (uint32_t)group)
                                         : w.ComputePipelineGetBindGroupLayout(p->compute, (uint32_t)group);
  WGPUBindGroupDescriptor d = {.layout = layout, .entryCount = (size_t)count, .entries = e};
  WGPUBindGroup g = w.DeviceCreateBindGroup(device, &d);
  w.BindGroupLayoutRelease(layout);
  if (caught(&c)) {
    if (g) w.BindGroupRelease(g);
    return NULL;
  }
  vgpu_bindings *out = malloc(sizeof *out);
  out->group = g;
  hold(out, bindings_let_go);
  return out;
}
void vgpu_bindings_free(vgpu_bindings *b) { free_held(b); }

static WGPUSurface surface_of(void *handle) {
  // With no GPU any window will do, also one that no window system knows.
  WGPUSurface s = no_gpu ? w.InstanceCreateSurface(instance, NULL) : vgpu_os_surface(&w, instance, handle);
  if (!s) fail_text("no surface for this window", NULL);
  return s;
}
// The number of a ghost's handle (gpu.h; ghost.c of the platform package makes them), or NULL: a real window's.
static int32_t *ghost_of(void *handle) {
  return (uintptr_t)handle & 1 ? (int32_t *)(void *)((char *)handle - 1) : NULL;
}
vgpu_surface *vgpu_surface_new(void *handle) {
  const int32_t *shown = no_gpu ? NULL : ghost_of(handle);
  WGPUSurface s = shown ? NULL : surface_of(handle);
  if (!s && !shown) return NULL;
  vgpu_surface *out = calloc(1, sizeof *out);
  out->frame.borrowed = 1;
  out->surface = s;
  out->shown = shown;
  out->handle = handle;
  out->after = surfaces;
  if (surfaces) surfaces->before = out;
  surfaces = out;
  return out;
}
static int current(vgpu_surface *s) { return !lost && s->generation == generation; }
// Forgets the frame that was acquired. `release`: if it wasn't shown, wgpu gives it back undrawn then, and
// ends the process if it can't: a frame of a lost device is left alone. Views of the frame go with it, whoever still
// has them: Direct3D sizes a window's images only when nothing refers to one, and wgpu ends the process otherwise.
static void frame_end(vgpu_surface *s, int release) {
  if (!s->frame.texture) return;
  if (!release && !s->shown && lost) s->stuck = 1;
  for (vgpu_texture *t = &s->frame, *after; t; t = after) {
    after = t->after;
    views_free(t);
    t->before = t->after = NULL;
  }
  if (release && !s->shown) w.TextureRelease(s->frame.texture);
  s->frame.texture = NULL;
}
// With a lost device's frame in it, it stays for good: Vulkan's ends the process when it goes before the frame does.
static void surface_release(vgpu_surface *s) {
  if (!s->stuck) w.SurfaceRelease(s->surface);
}
// A ghost has one texture in place of a swap chain. So it is no proof of what only that does: wait for the display, take
// turns between images, go out of date when the window changes, refuse a window a second one, or need the window's
// thread. Tests of these need a real window.
static int32_t size_ghost(vgpu_surface *s, int32_t width, int32_t height, int32_t format) {
  WGPUTextureDescriptor d = {.usage = WGPUTextureUsage_RenderAttachment | WGPUTextureUsage_CopySrc,
                             .dimension = WGPUTextureDimension_2D, .size = {(uint32_t)width, (uint32_t)height, 1},
                             .format = format_of(format), .mipLevelCount = 1, .sampleCount = 1};
  catcher c;
  catch_errors(&c);
  WGPUTexture t = w.DeviceCreateTexture(device, &d);
  if (caught(&c)) {
    if (t) w.TextureRelease(t);
    return 1;
  }
  if (s->ghost) w.TextureRelease(s->ghost);
  s->ghost = t;
  return 0;
}
static int offers(WGPUSurface s, WGPUCompositeAlphaMode mode) {
  WGPUSurfaceCapabilities can = {0};
  if (w.SurfaceGetCapabilities(s, adapter, &can) != WGPUStatus_Success) return 0;
  int found = 0;
  for (size_t i = 0; i < can.alphaModeCount; i++) found |= can.alphaModes[i] == mode;
  w.SurfaceCapabilitiesFreeMembers(can);
  return found;
}
static int32_t size_window(vgpu_surface *s, int32_t width, int32_t height, int32_t format, int32_t vsync,
                           int32_t latency, int32_t clear) {
  if (!s->surface || (s->generation && s->generation != generation)) {
    // It still has the lost device, and perhaps a frame of it.
    if (s->surface && vgpu_os_one_surface()) {
      surface_release(s);
      s->surface = NULL;
    }
    WGPUSurface fresh = surface_of(s->handle);
    if (!fresh) return 1;
    s->surface = fresh;
    s->stuck = 0; // the other one has the frame, and stays as it is
  }
  WGPUCompositeAlphaMode alpha = clear ? vgpu_os_clear() : WGPUCompositeAlphaMode_Auto;
  if (clear && !offers(s->surface, alpha)) {
    fail_text("nothing behind this window can show through it", NULL);
    return 1;
  }
  if (s->generation == generation && s->clear != clear) {
    // Its images were made with an alpha, or without: on Windows wgpu only sizes the ones there are.
    surface_release(s);
    s->generation = 0; // until all of this went well
    s->surface = surface_of(s->handle);
    if (!s->surface) return 1;
  }
  WGPUSurfaceConfigurationExtras extras = {
      .chain = {.sType = (WGPUSType)WGPUSType_SurfaceConfigurationExtras},
      .desiredMaximumFrameLatency = (uint32_t)latency};
  WGPUSurfaceConfiguration c = {.nextInChain = &extras.chain, .device = device, .format = format_of(format),
                                .usage = WGPUTextureUsage_RenderAttachment, .width = (uint32_t)width,
                                .height = (uint32_t)height, .alphaMode = alpha,
                                .presentMode = vsync ? WGPUPresentMode_Fifo : WGPUPresentMode_Immediate};
  catcher e;
  catch_errors(&e);
  if (!no_gpu) vgpu_os_sizing(s->handle, width, height);
  w.SurfaceConfigure(s->surface, &c);
  if (caught(&e)) return 1;
  vgpu_os_configured(s->handle);
  return 0;
}
int32_t vgpu_surface_configure(vgpu_surface *s, int32_t width, int32_t height, int32_t format, int32_t vsync,
                               int32_t latency, int32_t clear) {
  if (taken()) return 1;
  if (s->stuck && !vgpu_os_second_surface(driver_name)) {
    fail_text("the window keeps the last frame of the GPU that went away: open another", NULL);
    return 1;
  }
  // wgpu ends the process for these.
  if (width < 1 || height < 1 || (uint32_t)width > largest || (uint32_t)height > largest) {
    char size[64];
    snprintf(size, sizeof size, "%dx%d, at most %u a side", width, height, largest);
    fail_text("no surface of this size", size);
    return 1;
  }
  if (!s->shown && !no_gpu) {
    char why[256] = "";
    if (!vgpu_os_presentable(s->handle, why, sizeof why)) {
      fail_text("nothing can be shown in this window", why);
      return 1;
    }
  }
  frame_end(s, current(s));
  if (s->shown ? size_ghost(s, width, height, format) : size_window(s, width, height, format, vsync, latency, clear)) return 1;
  s->generation = generation;
  s->frame.width = width;
  s->frame.height = height;
  s->frame.format = s->format = format;
  s->frame.generation = generation;
  s->vsync = vsync;
  s->latency = latency;
  s->clear = clear;
  return 0;
}
vgpu_texture *vgpu_surface_acquire(vgpu_surface *s) {
  if (taken()) return NULL;
  if (s->generation != generation) {
    fail_text("the surface has no size: configure it", NULL);
    return NULL;
  }
  if (s->frame.texture) return &s->frame;
  if (s->shown) {
    if (!*s->shown) return NULL;
    s->frame.texture = s->ghost;
    s->frame.view = s->frame.target = w.TextureCreateView(s->ghost, NULL);
    return &s->frame;
  }
  if (!no_gpu && !vgpu_os_visible(s->handle)) return NULL;
  for (int again = 0; again < 2; again++) {
    WGPUSurfaceTexture t = {0};
    w.SurfaceGetCurrentTexture(s->surface, &t);
    if (t.status == WGPUSurfaceGetCurrentTextureStatus_SuccessOptimal ||
        t.status == WGPUSurfaceGetCurrentTextureStatus_SuccessSuboptimal) {
      s->frame.texture = t.texture;
      s->frame.view = s->frame.target = w.TextureCreateView(t.texture, NULL);
      return &s->frame;
    }
    if (t.texture) w.TextureRelease(t.texture);
    // The window changed under it: sized again it is as good as new.
    if (t.status != WGPUSurfaceGetCurrentTextureStatus_Outdated && t.status != WGPUSurfaceGetCurrentTextureStatus_Lost) break;
    if (vgpu_surface_configure(s, s->frame.width, s->frame.height, s->format, s->vsync, s->latency, s->clear)) break;
  }
  return NULL;
}
void vgpu_surface_present(vgpu_surface *s) {
  taken();
  if (!s->frame.texture) return;
  frame_end(s, !s->shown && current(s) && w.SurfacePresent(s->surface) == WGPUStatus_Success);
}
void vgpu_surface_free(vgpu_surface *s) {
  frame_end(s, current(s));
  if (s->before) s->before->after = s->after;
  else surfaces = s->after;
  if (s->after) s->after->before = s->before;
  if (s->surface) surface_release(s);
  if (s->ghost) w.TextureRelease(s->ghost);
  free(s);
}
void *vgpu_test_ghost(void *handle, int32_t shown) {
  int32_t *number = handle ? ghost_of(handle) : malloc(sizeof *number);
  *number = shown;
  return (char *)number + 1;
}
vgpu_read *vgpu_test_ghost_read(vgpu_surface *s) {
  if (!s->ghost) return NULL;
  vgpu_texture t = s->frame;
  t.texture = s->ghost;
  t.usage = VGPU_TEXTURE_READ;
  return vgpu_texture_read_start(&t);
}

// The times of passes. Those of one submit write two each into a query set of its own. Only when the GPU has
// done them are they copied out, and come back as a read does: Metal doesn't make the copy wait for the last
// pass's end, and what was there before would be taken for it.
enum { MOST_TIMED = 128, MOST_WAITING = 16 }; // passes of a submit, submits nobody has asked for yet
typedef struct {
  WGPUQuerySet clocks;
  int *idle;       // set when the GPU is done; NULL: not submitted
  vgpu_read *read; // after that
  int32_t count, given;
  int64_t submit;  // which one it is of
  char name[MOST_TIMED][sizeof next_name];
} timing;
static int32_t timing_on;
static WGPUBuffer clocks_out;
static WGPUQuerySet spare[MOST_WAITING + 1]; // that no submit has now
static int32_t spares;
static timing *now_timed;             // of what is being recorded, or NULL
static timing *waiting[MOST_WAITING]; // the oldest first
static int32_t waits;
static char last_name[sizeof next_name];
static int64_t submits, last_submit, untimed;

static void on_idle(WGPUQueueWorkDoneStatus status, WGPUStringView message, void *a, void *b) {
  (void)status; (void)message; (void)b;
  *(int *)a = 1;
}
static int *idle_later(void) {
  int *idle = calloc(1, sizeof *idle);
  w.QueueOnSubmittedWorkDone(queue, (WGPUQueueWorkDoneCallbackInfo){.mode = WGPUCallbackMode_AllowSpontaneous,
                                                                     .callback = on_idle, .userdata1 = idle});
  return idle;
}
static void timing_free(timing *t) {
  if (!t) return;
  spare[spares++] = t->clocks;
  if (t->read) vgpu_read_free(t->read);
  if (t->idle && *t->idle) free(t->idle); // else wgpu may still write to it
  free(t);
}
// On another device all begins anew.
static void clocks_forget(void) {
  if (now_timed) untimed += now_timed->count;
  timing_free(now_timed);
  now_timed = NULL;
  for (int32_t i = 0; i < waits; i++) {
    untimed += waiting[i]->count - waiting[i]->given;
    timing_free(waiting[i]);
  }
  waits = 0;
  while (spares) w.QuerySetRelease(spare[--spares]);
  if (clocks_out) w.BufferRelease(clocks_out);
  clocks_out = NULL;
}
int32_t vgpu_time(int32_t on) {
  timing_on = on && has_clock;
  return on && !has_clock;
}
static timing *timing_new(void) {
  catcher c;
  catch_errors(&c);
  if (!clocks_out) {
    WGPUBufferDescriptor b = {.usage = WGPUBufferUsage_QueryResolve | WGPUBufferUsage_CopySrc, .size = MOST_TIMED * 16};
    clocks_out = w.DeviceCreateBuffer(device, &b);
  }
  WGPUQuerySetDescriptor q = {.type = WGPUQueryType_Timestamp, .count = MOST_TIMED * 2};
  timing *t = calloc(1, sizeof *t);
  t->clocks = spares ? spare[--spares] : w.DeviceCreateQuerySet(device, &q);
  if (!caught(&c)) return t;
  timing_free(t);
  clocks_forget();
  timing_on = 0;
  return NULL;
}
// What the pass about to begin is given to be timed, or NULL.
static const WGPUPassTimestampWrites *clocked(WGPUPassTimestampWrites *into, const char *name) {
  if (!timing_on || lost) return NULL;
  if (waits == MOST_WAITING || (now_timed && now_timed->count == MOST_TIMED) ||
      (!now_timed && !(now_timed = timing_new()))) {
    untimed++;
    return NULL;
  }
  uint32_t i = (uint32_t)now_timed->count++;
  snprintf(now_timed->name[i], sizeof now_timed->name[i], "%s", name);
  *into = (WGPUPassTimestampWrites){.querySet = now_timed->clocks, .beginningOfPassWriteIndex = i * 2,
                                    .endOfPassWriteIndex = i * 2 + 1};
  return into;
}
// After a submit, or after what was recorded was dropped.
static void clocks_sent(int bad) {
  timing *t = now_timed;
  now_timed = NULL;
  if (!t) return;
  if (bad) {
    untimed += t->count;
    timing_free(t);
    return;
  }
  t->submit = submits;
  t->idle = idle_later();
  waiting[waits++] = t;
}
// Asks for the times of what the GPU has done. How many it asked for.
static int32_t clocks_copy(void) {
  int32_t n = 0;
  for (int32_t i = 0; i < waits && !lost; i++) {
    timing *t = waiting[i];
    if (t->read || !*t->idle) continue;
    uint64_t size = (uint64_t)t->count * 16;
    catcher c;
    catch_errors(&c);
    t->read = read_new(size);
    if (!t->read) { caught(&c); return n; }
    WGPUCommandEncoder e = w.DeviceCreateCommandEncoder(device, NULL);
    w.CommandEncoderResolveQuerySet(e, t->clocks, 0, (uint32_t)t->count * 2, clocks_out, 0);
    w.CommandEncoderCopyBufferToBuffer(e, clocks_out, 0, t->read->staging, 0, size);
    WGPUCommandBuffer b = w.CommandEncoderFinish(e, NULL);
    w.CommandEncoderRelease(e);
    if (caught(&c)) {
      t->read->done = -1;
    } else {
      w.QueueSubmit(queue, 1, &b);
      read_map(t->read);
    }
    w.CommandBufferRelease(b);
    n++;
  }
  return n;
}
int32_t vgpu_timed(double *into) {
  if (waits && !lost) w.DevicePoll(device, 0, NULL);
  clocks_copy();
  while (waits) {
    timing *t = waiting[0];
    int32_t state = lost ? -1 : t->read ? vgpu_read_done(t->read) : 0;
    if (!state) return 0;
    if (state > 0 && t->given < t->count) {
      const uint64_t *at = w.BufferGetConstMappedRange(t->read->staging, 0, t->read->size);
      double ms = w.QueueGetTimestampPeriod(queue) / 1e6;
      into[0] = (double)at[t->given * 2] * ms;
      into[1] = (double)at[t->given * 2 + 1] * ms;
      memcpy(last_name, t->name[t->given++], sizeof last_name);
      last_submit = t->submit;
      return 1;
    }
    untimed += t->count - t->given; // that couldn't be read
    timing_free(t);
    waits--;
    memmove(waiting, waiting + 1, (size_t)waits * sizeof *waiting);
  }
  return 0;
}
const char *vgpu_timed_name(void) { return last_name; }
int64_t vgpu_timed_submit(void) { return last_submit; }
int64_t vgpu_submits(void) { return submits; }
int64_t vgpu_untimed(void) { return untimed; }
int64_t vgpu_answered(void) { return waits ? waiting[0]->submit - 1 : submits; }

void vgpu_pass_begin_targets(const vgpu_pass_desc *p, const vgpu_pass_target *targets, int32_t count) {
  WGPURenderPassColorAttachment colors[MAX_TARGETS];
  if (count > MAX_TARGETS) count = MAX_TARGETS;
  if (!device) return;
  if (p->depth && spoils(p->depth->target)) return;
  for (int32_t i = 0; i < count; i++) {
    const vgpu_pass_target *t = &targets[i];
    if (spoils(t->color->target) || (t->resolve && spoils(t->resolve->target))) return;
    colors[i] = (WGPURenderPassColorAttachment){
        .view = t->color->target, .depthSlice = WGPU_DEPTH_SLICE_UNDEFINED,
        .resolveTarget = t->resolve ? t->resolve->target : NULL, .loadOp = t->clear ? WGPULoadOp_Clear : WGPULoadOp_Load,
        .storeOp = t->resolve && !t->keep ? WGPUStoreOp_Discard : WGPUStoreOp_Store, .clearValue = {t->r, t->g, t->b, t->a}};
  }
  WGPUStoreOp after = p->drop_depth ? WGPUStoreOp_Discard : WGPUStoreOp_Store;
  WGPURenderPassDepthStencilAttachment depth = {
      .view = p->depth ? p->depth->target : NULL, .depthLoadOp = p->clear_depth ? WGPULoadOp_Clear : WGPULoadOp_Load,
      .depthStoreOp = after, .depthClearValue = (float)p->depth_value};
  if (p->depth && p->depth->format == VGPU_FORMAT_DEPTH24_STENCIL8) {
    depth.stencilLoadOp = p->clear_stencil ? WGPULoadOp_Clear : WGPULoadOp_Load;
    depth.stencilStoreOp = after;
    depth.stencilClearValue = p->stencil_value;
  }
  WGPUStringView name = named();
  WGPUPassTimestampWrites clock;
  WGPURenderPassDescriptor d = {.label = name, .timestampWrites = clocked(&clock, name.data), .colorAttachmentCount = (size_t)count, .colorAttachments = colors,
                                .depthStencilAttachment = p->depth ? &depth : NULL};
  pass = w.CommandEncoderBeginRenderPass(recording(), &d);
}
void vgpu_pass_begin(const vgpu_pass_desc *p) {
  vgpu_pass_target t = {p->color, p->resolve, p->clear, 0, p->r, p->g, p->b, p->a};
  vgpu_pass_begin_targets(p, &t, p->color ? 1 : 0);
}
void vgpu_pass_pipeline(vgpu_pipeline *p) {
  if (pass && !spoils(p->render)) w.RenderPassEncoderSetPipeline(pass, p->render);
}
void vgpu_pass_bind(int32_t group, vgpu_bindings *b) {
  if (!pass || spoils(b->group)) return;
  w.RenderPassEncoderSetBindGroup(pass, (uint32_t)group, b->group, 0, NULL);
}
void vgpu_pass_scissor(int32_t x, int32_t y, int32_t width, int32_t height) {
  if (!pass) return;
  w.RenderPassEncoderSetScissorRect(pass, (uint32_t)x, (uint32_t)y, (uint32_t)width, (uint32_t)height);
}
void vgpu_pass_viewport(double x, double y, double width, double height, double near, double far) {
  if (!pass) return;
  w.RenderPassEncoderSetViewport(pass, (float)x, (float)y, (float)width, (float)height, (float)near, (float)far);
}
void vgpu_pass_stencil(uint32_t reference) {
  if (pass) w.RenderPassEncoderSetStencilReference(pass, reference);
}
void vgpu_pass_index(vgpu_buffer *b, int32_t wide) {
  if (!pass || spoils(b->buffer)) return;
  w.RenderPassEncoderSetIndexBuffer(pass, b->buffer, wide ? WGPUIndexFormat_Uint32 : WGPUIndexFormat_Uint16, 0,
                                    b->size ? b->size : 4);
}
void vgpu_pass_draw(int32_t vertices, int32_t instances, int32_t first_vertex, int32_t first_instance) {
  if (!pass) return;
  w.RenderPassEncoderDraw(pass, (uint32_t)vertices, (uint32_t)instances, (uint32_t)first_vertex,
                          (uint32_t)first_instance);
}
void vgpu_pass_draw_indexed(int32_t indices, int32_t instances, int32_t first_index, int32_t base_vertex,
                            int32_t first_instance) {
  if (!pass) return;
  w.RenderPassEncoderDrawIndexed(pass, (uint32_t)indices, (uint32_t)instances, (uint32_t)first_index, base_vertex,
                                 (uint32_t)first_instance);
}
void vgpu_pass_draw_indexed_indirect(vgpu_buffer *b, int64_t offset) {
  if (pass && !spoils(b->buffer)) w.RenderPassEncoderDrawIndexedIndirect(pass, b->buffer, (uint64_t)offset);
}
void vgpu_pass_end(void) {
  if (!pass) return;
  w.RenderPassEncoderEnd(pass);
  w.RenderPassEncoderRelease(pass);
  pass = NULL;
}
void vgpu_compute_begin(void) {
  if (!device) return;
  WGPUStringView name = named();
  WGPUPassTimestampWrites clock;
  WGPUComputePassDescriptor d = {.label = name, .timestampWrites = clocked(&clock, name.data)};
  compute = w.CommandEncoderBeginComputePass(recording(), &d);
}
void vgpu_compute_pipeline(vgpu_pipeline *p) {
  if (compute && !spoils(p->compute)) w.ComputePassEncoderSetPipeline(compute, p->compute);
}
void vgpu_compute_bind(int32_t group, vgpu_bindings *b) {
  if (compute && !spoils(b->group)) w.ComputePassEncoderSetBindGroup(compute, (uint32_t)group, b->group, 0, NULL);
}
void vgpu_compute_dispatch(int32_t x, int32_t y, int32_t z) {
  if (compute) w.ComputePassEncoderDispatchWorkgroups(compute, (uint32_t)x, (uint32_t)y, (uint32_t)z);
}
void vgpu_compute_dispatch_indirect(vgpu_buffer *b, int64_t offset) {
  if (compute && !spoils(b->buffer)) w.ComputePassEncoderDispatchWorkgroupsIndirect(compute, b->buffer, (uint64_t)offset);
}
void vgpu_compute_end(void) {
  if (!compute) return;
  w.ComputePassEncoderEnd(compute);
  w.ComputePassEncoderRelease(compute);
  compute = NULL;
}
int32_t vgpu_submit(void) {
  look_back();
  if (in_pass()) return 2;
  // Not finished either on a lost device: wgpu then keeps it for good, and the device with it.
  if (taken() || spoilt) {
    if (encoder) w.CommandEncoderRelease(encoder);
    encoder = NULL;
    spoilt = 0;
    clocks_sent(1);
    if (!gone()) of_before(NULL);
    return 1;
  }
  if (!encoder) return gone();
  catcher e;
  catch_errors(&e);
  WGPUCommandBuffer c = w.CommandEncoderFinish(encoder, NULL);
  w.CommandEncoderRelease(encoder);
  encoder = NULL;
  // An invalid one must not reach QueueSubmit, which ends the process.
  int bad = caught(&e);
  if (!bad) {
    w.QueueSubmit(queue, 1, &c);
    submits++, unsent_bytes = 0;
  }
  w.CommandBufferRelease(c);
  clocks_sent(bad);
  return bad;
}
// Until the GPU has done everything; gives up when the device is lost.
static void idle_now(void) {
  int *idle = idle_later();
  for (int32_t i = 0; !*idle && !taken(); i++) {
    w.DevicePoll(device, 0, NULL);
    if (*idle) break;
    vgpu_os_nap();
    impatient(i);
  }
  if (*idle) free(idle); // else wgpu may still write to it
}
int32_t vgpu_wait(void) {
  if (in_pass()) return 2;
  vgpu_submit();
  if (taken()) return 1;
  w.QueueSubmit(queue, 0, NULL); // what was only written waits for a submit too
  unsent_bytes = 0; // the wait sent it
  idle_now();
  if (clocks_copy()) idle_now();
  return gone();
}
