// A GPU that isn't there (VELVET_GPU=none), in wgpu-native's place behind wgpu.c: what it is told is checked
// by WebGPU's rules, as far as velvet can break them, and written down (`vgpu_none_calls`); nothing is
// drawn, no contents are kept, and reading back is an error. Of shaders it knows what wgsl.h finds.
#include <stdarg.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "functions.h"
#include "wgsl.h"

// WebGPU's default limits, which wgpu.c asks for on every GPU.
enum { MOST_SIDE = 8192, MOST_LAYERS = 256, MOST_BUFFER = 268435456, MOST_GROUPS = 4, MOST_COLORS = 8, MOST_STORAGE = 8 };
enum { MOST_CALLS = 1 << 20 }; // bytes of calls kept for who asks

typedef struct { _Atomic int32_t refs; WGPUDevice device; } head; // every object's first member
typedef struct { char *at; size_t length, room; } text;

struct WGPUInstanceImpl { head h; };
struct WGPUAdapterImpl { head h; };
struct WGPUQueueImpl { head h; };
struct WGPUDeviceImpl {
  head h;
  _Atomic int32_t destroyed;
  WGPUDeviceLostCallbackInfo on_lost;
  WGPUUncapturedErrorCallbackInfo on_error;
  WGPUQueue queue;
  WGPUBuffer mapping; // those asked for, in a list: `DevicePoll` answers
};
struct WGPUBufferImpl {
  head h;
  uint64_t size;
  WGPUBufferUsage usage;
  WGPUBuffer next;
  WGPUBufferMapCallbackInfo on_map; // no callback: not asked for
};
struct WGPUTextureImpl {
  head h;
  uint32_t width, height, layers, mips, samples;
  WGPUTextureFormat format;
  WGPUTextureUsage usage;
  int64_t bytes;
  WGPUSurface surface; // whose frame it is, which it holds, or NULL
};
struct WGPUTextureViewImpl {
  head h;
  WGPUTexture texture;
  uint32_t mip, mips, layers;
  WGPUTextureViewDimension dimension;
};
struct WGPUSamplerImpl { head h; int32_t compares; };
struct WGPUShaderModuleImpl { head h; wgsl *source; };
// What a pipeline's entry points use: its bind groups must be just that.
typedef struct { head h; int32_t count; wgsl_resource at[WGSL_MOST * 2]; } slots;
struct WGPURenderPipelineImpl {
  head h;
  slots *slots;
  int32_t colors;
  WGPUTextureFormat color[MOST_COLORS], depth;
  uint32_t samples;
};
struct WGPUComputePipelineImpl { head h; slots *slots; };
struct WGPUBindGroupLayoutImpl { head h; slots *slots; int32_t group; };
struct WGPUBindGroupImpl {
  head h;
  slots *slots;
  int32_t group, count;
  struct { WGPUBuffer buffer; WGPUTextureView view; } holds[16]; // as wgpu does, until it is released
};
struct WGPUCommandEncoderImpl {
  head h;
  text calls;
  char error[512];
  WGPUTextureView *draws; // what its passes draw into, which it holds
  int32_t count, room;
};
struct WGPUCommandBufferImpl { head h; text calls; };
struct WGPURenderPassEncoderImpl {
  head h;
  WGPUCommandEncoder encoder;
  uint32_t width, height, samples;
  int32_t colors;
  WGPUTextureFormat color[MOST_COLORS], depth;
  WGPURenderPipeline pipeline;
  WGPUBindGroup group[MOST_GROUPS];
  uint64_t indices; // that the index buffer holds
};
struct WGPUComputePassEncoderImpl {
  head h;
  WGPUCommandEncoder encoder;
  WGPUComputePipeline pipeline;
  WGPUBindGroup group[MOST_GROUPS];
};
struct WGPUSurfaceImpl {
  head h;
  uint32_t width, height;
  WGPUTextureFormat format;
  WGPUTexture frame;
  int32_t frames; // there are of it, also shown ones that something still holds
};

static _Atomic int64_t live; // bytes of buffers and textures
static text calls;           // under `writing`: pipelines are made on any thread
static pthread_mutex_t writing = PTHREAD_MUTEX_INITIALIZER;

static void append(text *t, const char *s, size_t n) {
  if (t->length + n + 1 > t->room) {
    t->room = (t->length + n + 1) * 2;
    t->at = realloc(t->at, t->room);
  }
  memcpy(t->at + t->length, s, n);
  t->length += n;
  t->at[t->length] = 0;
}
static void record(const char *s, size_t n) {
  pthread_mutex_lock(&writing);
  if (calls.length + n > MOST_CALLS) { // nobody asks: the older half goes
    char *half = strchr(calls.at + calls.length / 2, '\n');
    size_t from = half ? (size_t)(half + 1 - calls.at) : calls.length;
    memmove(calls.at, calls.at + from, calls.length - from + 1);
    calls.length -= from;
  }
  append(&calls, s, n);
  pthread_mutex_unlock(&writing);
}
static void say(WGPUCommandEncoder e, const char *format, ...) __attribute__((format(printf, 2, 3)));
// Into the encoder's calls, which count when they are submitted; without one, at once.
static void say(WGPUCommandEncoder e, const char *format, ...) {
  char line[256];
  va_list list;
  va_start(list, format);
  int n = vsnprintf(line, sizeof line - 1, format, list);
  va_end(list);
  if (n > (int)sizeof line - 2) n = sizeof line - 2;
  line[n++] = '\n';
  if (e) append(&e->calls, line, (size_t)n);
  else record(line, (size_t)n);
}
const char *vgpu_none_calls(void) {
  static text given;
  pthread_mutex_lock(&writing);
  free(given.at);
  given = calls;
  calls = (text){0};
  pthread_mutex_unlock(&writing);
  return given.at ? given.at : "";
}
int64_t vgpu_none_memory(void) { return live; }

// " name" of what has one, else nothing.
typedef struct { char text[70]; } named;
static named name_of(WGPUStringView label) {
  named n = {""};
  size_t length = !label.data ? 0 : label.length == WGPU_STRLEN ? strlen(label.data) : label.length;
  if (length) snprintf(n.text, sizeof n.text, " %.*s", (int)length, label.data);
  return n;
}
static WGPUStringView view(const char *s) { return (WGPUStringView){s, strlen(s)}; }
static void report(WGPUDevice d, const char *message) {
  d->on_error.callback(&d, WGPUErrorType_Validation, view(message), d->on_error.userdata1, d->on_error.userdata2);
}
static void refuse(WGPUDevice d, const char *format, ...) __attribute__((format(printf, 2, 3)));
static void refuse(WGPUDevice d, const char *format, ...) {
  char message[1024];
  va_list list;
  va_start(list, format);
  vsnprintf(message, sizeof message, format, list);
  va_end(list);
  report(d, message);
}
// What is wrong while recording is told when it is finished, as WebGPU does.
static void spoil(WGPUCommandEncoder e, const char *format, ...) __attribute__((format(printf, 2, 3)));
static void spoil(WGPUCommandEncoder e, const char *format, ...) {
  if (e->error[0]) return;
  va_list list;
  va_start(list, format);
  vsnprintf(e->error, sizeof e->error, format, list);
  va_end(list);
}
static int alive(WGPUDevice d) {
  if (!d->destroyed) return 1;
  d->on_lost.callback(&d, WGPUDeviceLostReason_Destroyed, view("it was destroyed"), d->on_lost.userdata1,
                      d->on_lost.userdata2);
  return 0;
}
static void *object(size_t size, WGPUDevice d) {
  head *h = calloc(1, size);
  h->refs = 1;
  h->device = d;
  return h;
}
static void *keep(void *o) {
  ((head *)o)->refs++;
  return o;
}
// Whether that was the last one.
static int last(void *o) { return o && --((head *)o)->refs == 0; }

static const struct { WGPUTextureFormat format; const char *name; uint32_t bytes; int32_t depth, stencil, blends; } formats[] = {
    {WGPUTextureFormat_BGRA8Unorm, "bgra8", 4, 0, 0, 1},
    {WGPUTextureFormat_RGBA8Unorm, "rgba8", 4, 0, 0, 1},
    {WGPUTextureFormat_R8Unorm, "r8", 1, 0, 0, 1},
    {WGPUTextureFormat_RGBA16Float, "rgba16f", 8, 0, 0, 1},
    {WGPUTextureFormat_Depth32Float, "depth32f", 4, 1, 0, 0},
    {WGPUTextureFormat_BGRA8UnormSrgb, "bgra8-srgb", 4, 0, 0, 1},
    {WGPUTextureFormat_RGBA8UnormSrgb, "rgba8-srgb", 4, 0, 0, 1},
    {WGPUTextureFormat_R16Float, "r16f", 2, 0, 0, 1},
    {WGPUTextureFormat_RG16Float, "rg16f", 4, 0, 0, 1},
    {WGPUTextureFormat_R32Float, "r32f", 4, 0, 0, 0},
    {WGPUTextureFormat_RG32Float, "rg32f", 8, 0, 0, 0},
    {WGPUTextureFormat_RGBA32Float, "rgba32f", 16, 0, 0, 0},
    {WGPUTextureFormat_Depth24PlusStencil8, "depth24-stencil8", 4, 1, 1, 0},
    {WGPUTextureFormat_Undefined, "none", 0, 0, 0, 0}}; // the last: also for what isn't here
static int32_t find(WGPUTextureFormat f) {
  int32_t i = 0;
  while (formats[i].format != f && formats[i].format != WGPUTextureFormat_Undefined) i++;
  return i;
}
#define FORMAT(f) (formats[find(f)])
static uint32_t at_level(uint32_t side, uint32_t mip) { return side >> mip > 1 ? side >> mip : 1; }

// The device.

static WGPUInstance none_CreateInstance(const WGPUInstanceDescriptor *p) {
  (void)p;
  return object(sizeof(struct WGPUInstanceImpl), NULL);
}
static WGPUFuture none_InstanceRequestAdapter(WGPUInstance i, const WGPURequestAdapterOptions *o,
                                              WGPURequestAdapterCallbackInfo c) {
  (void)i; (void)o;
  c.callback(WGPURequestAdapterStatus_Success, object(sizeof(struct WGPUAdapterImpl), NULL), view(""), c.userdata1,
             c.userdata2);
  return (WGPUFuture){0};
}
static WGPUStatus none_AdapterGetInfo(WGPUAdapter a, WGPUAdapterInfo *info) {
  (void)a;
  *info = (WGPUAdapterInfo){.device = view("none (VELVET_GPU=none)")};
  return WGPUStatus_Success;
}
static void none_AdapterInfoFreeMembers(WGPUAdapterInfo info) { (void)info; }
static WGPUBool none_AdapterHasFeature(WGPUAdapter a, WGPUFeatureName f) {
  (void)a;
  return f == WGPUFeatureName_Float32Filterable;
}
static WGPUStatus none_AdapterGetLimits(WGPUAdapter a, WGPULimits *l) {
  (void)a;
  l->maxStorageBuffersPerShaderStage = MOST_STORAGE;
  return WGPUStatus_Success;
}
static void none_AdapterRelease(WGPUAdapter a) { if (last(a)) free(a); }
static WGPUFuture none_AdapterRequestDevice(WGPUAdapter a, const WGPUDeviceDescriptor *p, WGPURequestDeviceCallbackInfo c) {
  (void)a;
  WGPUDevice d = object(sizeof *d, NULL);
  d->on_lost = p->deviceLostCallbackInfo;
  d->on_error = p->uncapturedErrorCallbackInfo;
  d->queue = object(sizeof *d->queue, d);
  const WGPUChainedStruct *x = p->nextInChain;
  while (x && x->sType != (WGPUSType)WGPUSType_DeviceExtras) x = x->next;
  int small = x && ((const WGPUDeviceExtras *)x)->memoryHints == WGPUMemoryHints_MemoryUsage;
  say(NULL, "device%s", small ? ", small blocks" : "");
  c.callback(WGPURequestDeviceStatus_Success, d, view(""), c.userdata1, c.userdata2);
  return (WGPUFuture){0};
}
static WGPUQueue none_DeviceGetQueue(WGPUDevice d) { return d->queue; }
static WGPUStatus none_DeviceGetLimits(WGPUDevice d, WGPULimits *l) {
  (void)d;
  l->maxTextureDimension2D = MOST_SIDE;
  l->maxStorageBuffersPerShaderStage = MOST_STORAGE;
  return WGPUStatus_Success;
}
static void none_DeviceDestroy(WGPUDevice d) { d->destroyed = 1; }
// Objects ask their device whether it is lost, so none goes.
static void none_DeviceAddRef(WGPUDevice d) { (void)d; }
static void none_DeviceRelease(WGPUDevice d) { (void)d; }
static void none_QueueRelease(WGPUQueue q) { (void)q; }
static WGPUFuture none_QueueOnSubmittedWorkDone(WGPUQueue q, WGPUQueueWorkDoneCallbackInfo c) {
  (void)q;
  c.callback(WGPUQueueWorkDoneStatus_Success, view(""), c.userdata1, c.userdata2);
  return (WGPUFuture){0};
}

// Buffers.

static WGPUBuffer none_DeviceCreateBuffer(WGPUDevice d, const WGPUBufferDescriptor *p) {
  if (!alive(d)) return NULL;
  if (p->size > MOST_BUFFER) {
    refuse(d, "a buffer of %llu bytes, at most %d", (unsigned long long)p->size, MOST_BUFFER);
    return NULL;
  }
  WGPUBuffer b = object(sizeof *b, d);
  b->size = p->size;
  b->usage = p->usage;
  live += (int64_t)b->size;
  if (!(p->usage & WGPUBufferUsage_MapRead)) say(NULL, "buffer %llu%s", (unsigned long long)p->size, name_of(p->label).text);
  return b;
}
static int fits(WGPUBuffer b, uint64_t offset, uint64_t size) { return offset <= b->size && size <= b->size - offset; }
static void none_QueueWriteBuffer(WGPUQueue q, WGPUBuffer b, uint64_t offset, const void *data, size_t size) {
  (void)data;
  WGPUDevice d = q->h.device;
  if (!alive(d)) return;
  if (b->h.device != d) refuse(d, "the buffer is another device's");
  else if (offset % 4 || size % 4) refuse(d, "a write of %zu bytes at %llu: not multiples of 4", size, (unsigned long long)offset);
  else if (!fits(b, offset, size)) refuse(d, "a write of %zu bytes at %llu of a buffer of %llu", size, (unsigned long long)offset, (unsigned long long)b->size);
  else say(NULL, "write buffer %llu+%zu", (unsigned long long)offset, size);
}
static void none_BufferRelease(WGPUBuffer b);
// Tells who asked for the contents that there are none, or that it was called off.
static void answer(WGPUBuffer b, WGPUMapAsyncStatus status, const char *why) {
  WGPUBufferMapCallbackInfo c = b->on_map;
  for (WGPUBuffer *at = &b->h.device->mapping; *at; at = &(*at)->next) {
    if (*at == b) { *at = b->next; break; }
  }
  b->on_map = (WGPUBufferMapCallbackInfo){0};
  c.callback(status, view(why), c.userdata1, c.userdata2);
  none_BufferRelease(b); // the list's
}
static WGPUFuture none_BufferMapAsync(WGPUBuffer b, WGPUMapMode mode, size_t offset, size_t size, WGPUBufferMapCallbackInfo c) {
  (void)mode; (void)offset; (void)size;
  if (!alive(b->h.device)) return (WGPUFuture){0};
  b->on_map = c;
  // Who asked may let go of it before the answer, which a lost device gives late.
  keep(b);
  b->next = b->h.device->mapping;
  b->h.device->mapping = b;
  return (WGPUFuture){0};
}
static WGPUBool none_DevicePoll(WGPUDevice d, WGPUBool wait, const WGPUSubmissionIndex *i) {
  (void)wait; (void)i;
  while (d->mapping) answer(d->mapping, WGPUMapAsyncStatus_Error, "VELVET_GPU=none draws nothing and keeps nothing");
  return 1;
}
static const void *none_BufferGetConstMappedRange(WGPUBuffer b, size_t offset, size_t size) {
  (void)b; (void)offset; (void)size;
  return NULL; // never mapped
}
static void none_BufferUnmap(WGPUBuffer b) {
  // A lost device answers only when it is asked again.
  if (b->on_map.callback && !b->h.device->destroyed) answer(b, WGPUMapAsyncStatus_Aborted, "called off");
}
static void none_BufferRelease(WGPUBuffer b) {
  if (!last(b)) return;
  live -= (int64_t)b->size;
  free(b);
}

// Textures.

static uint32_t most_mips(uint32_t width, uint32_t height) {
  uint32_t n = 1;
  for (uint32_t side = width > height ? width : height; side > 1; side >>= 1) n++;
  return n;
}
static void none_SurfaceRelease(WGPUSurface s) { if (last(s)) free(s); }
static WGPUTexture none_DeviceCreateTexture(WGPUDevice d, const WGPUTextureDescriptor *p) {
  if (!alive(d)) return NULL;
  WGPUExtent3D s = p->size;
  uint32_t n = s.depthOrArrayLayers;
  const char *why = NULL;
  if (!s.width || !s.height || !n) why = "an empty texture";
  else if (s.width > MOST_SIDE || s.height > MOST_SIDE || n > MOST_LAYERS) why = "at most 8192 pixels a side and 256 layers";
  else if (!FORMAT(p->format).bytes) why = "no format";
  else if (!p->usage) why = "a texture for no use";
  else if (!p->mipLevelCount || p->mipLevelCount > most_mips(s.width, s.height)) why = "more levels than its size has";
  else if (p->sampleCount != 1 && p->sampleCount != 4) why = "1 or 4 samples";
  else if (p->sampleCount == 4 && (p->mipLevelCount > 1 || n > 1)) why = "4 samples have one level and layer";
  else if (p->sampleCount == 4 && !(p->usage & WGPUTextureUsage_RenderAttachment)) why = "4 samples are for a target";
  if (why) {
    refuse(d, "%s: %ux%u, %u layers, %u levels, %u samples, %s", why, s.width, s.height, n, p->mipLevelCount,
           p->sampleCount, FORMAT(p->format).name);
    return NULL;
  }
  WGPUTexture t = object(sizeof *t, d);
  *t = (struct WGPUTextureImpl){.h = {1, d}, .width = s.width, .height = s.height, .layers = n, .mips = p->mipLevelCount,
                                .samples = p->sampleCount, .format = p->format, .usage = p->usage};
  for (uint32_t i = 0; i < t->mips; i++) {
    t->bytes += (int64_t)at_level(s.width, i) * at_level(s.height, i) * n * t->samples * FORMAT(p->format).bytes;
  }
  live += t->bytes;
  say(NULL, "texture %ux%u %s%s", s.width, s.height, FORMAT(p->format).name, name_of(p->label).text);
  return t;
}
static void none_TextureAddRef(WGPUTexture t) { keep(t); }
static void none_TextureRelease(WGPUTexture t) {
  if (!last(t)) return;
  live -= t->bytes;
  if (t->surface) {
    if (t->surface->frame == t) t->surface->frame = NULL;
    t->surface->frames--;
    none_SurfaceRelease(t->surface);
  }
  free(t);
}
static WGPUTextureView none_TextureCreateView(WGPUTexture t, const WGPUTextureViewDescriptor *p) {
  WGPUDevice d = t->h.device;
  if (!alive(d)) return NULL;
  WGPUTextureViewDescriptor all = {.mipLevelCount = 1, .arrayLayerCount = 1, .dimension = WGPUTextureViewDimension_2D};
  if (!p) p = &all;
  uint32_t n = p->arrayLayerCount;
  const char *why = NULL;
  if (!p->mipLevelCount || p->baseMipLevel + p->mipLevelCount > t->mips) why = "levels it hasn't";
  else if (!n || p->baseArrayLayer + n > t->layers) why = "layers it hasn't";
  else if (p->dimension == WGPUTextureViewDimension_2D && n != 1) why = "a flat view of several layers";
  else if (p->dimension == WGPUTextureViewDimension_Cube && n != 6) why = "a cube has 6 layers";
  else if (p->dimension == WGPUTextureViewDimension_CubeArray && n % 6) why = "cubes have 6 layers each";
  else if ((p->dimension == WGPUTextureViewDimension_Cube || p->dimension == WGPUTextureViewDimension_CubeArray) && t->width != t->height) why = "a cube's faces are squares";
  if (why) {
    refuse(d, "a view: %s (%u levels, %u layers)", why, t->mips, t->layers);
    return NULL;
  }
  WGPUTextureView v = object(sizeof *v, d);
  v->texture = keep(t);
  v->mip = p->baseMipLevel;
  v->mips = p->mipLevelCount;
  v->layers = n;
  v->dimension = p->dimension;
  return v;
}
static void none_TextureViewRelease(WGPUTextureView v) {
  if (!last(v)) return;
  none_TextureRelease(v->texture);
  free(v);
}
// Why this part of a texture can't be copied from or to, or NULL.
static const char *part(WGPUDevice d, const WGPUTexelCopyTextureInfo *i, const WGPUExtent3D *s, WGPUTextureUsage use) {
  WGPUTexture t = i->texture;
  if (t->h.device != d) return "the texture is another device's";
  if (!(t->usage & use)) return use == WGPUTextureUsage_CopySrc ? "the texture is not for reading" : "the texture is not for writing";
  if (t->samples != 1) return "a texture of 4 samples can't be copied";
  if (i->mipLevel >= t->mips || i->origin.x + s->width > at_level(t->width, i->mipLevel) ||
      i->origin.y + s->height > at_level(t->height, i->mipLevel) || i->origin.z + s->depthOrArrayLayers > t->layers) {
    return "a part outside the texture";
  }
  return NULL;
}
static void none_QueueWriteTexture(WGPUQueue q, const WGPUTexelCopyTextureInfo *to, const void *data, size_t size,
                                   const WGPUTexelCopyBufferLayout *from, const WGPUExtent3D *s) {
  (void)data;
  WGPUDevice d = q->h.device;
  if (!alive(d)) return;
  const char *why = part(d, to, s, WGPUTextureUsage_CopyDst);
  uint64_t row = (uint64_t)s->width * FORMAT(to->texture->format).bytes;
  if (!why && FORMAT(to->texture->format).depth) why = "a depth texture can't be written";
  if (!why && s->height && (from->bytesPerRow < row || size < (uint64_t)from->bytesPerRow * (s->height - 1) + row)) {
    why = "less data than the part has";
  }
  if (why) refuse(d, "a write of %ux%u at %u,%u: %s", s->width, s->height, to->origin.x, to->origin.y, why);
  else say(NULL, "write texture %u,%u %ux%u", to->origin.x, to->origin.y, s->width, s->height);
}
static WGPUSampler none_DeviceCreateSampler(WGPUDevice d, const WGPUSamplerDescriptor *p) {
  if (!alive(d)) return NULL;
  int smooth = p->magFilter == WGPUFilterMode_Linear && p->minFilter == WGPUFilterMode_Linear &&
               p->mipmapFilter == WGPUMipmapFilterMode_Linear;
  if (!p->maxAnisotropy || (p->maxAnisotropy > 1 && !smooth)) {
    refuse(d, "a sampler of anisotropy %u: at least 1, and more only when all is smooth", p->maxAnisotropy);
    return NULL;
  }
  WGPUSampler s = object(sizeof *s, d);
  s->compares = p->compare != WGPUCompareFunction_Undefined;
  return s;
}
static void none_SamplerRelease(WGPUSampler s) { if (last(s)) free(s); }

// Shaders and pipelines.

static WGPUShaderModule none_DeviceCreateShaderModule(WGPUDevice d, const WGPUShaderModuleDescriptor *p) {
  if (!alive(d)) return NULL;
  WGPUStringView code = ((const WGPUShaderSourceWGSL *)p->nextInChain)->code;
  wgsl *w = wgsl_read(code.data, code.length);
  if (w->error[0]) {
    report(d, w->error);
    wgsl_free(w);
    return NULL;
  }
  WGPUShaderModule m = object(sizeof *m, d);
  m->source = w;
  return m;
}
static void none_ShaderModuleRelease(WGPUShaderModule m) {
  if (!last(m)) return;
  wgsl_free(m->source);
  free(m);
}
static void slots_release(slots *s) { if (last(s)) free(s); }
// Adds what an entry point uses. 0: it isn't there, which is reported.
static int add(WGPUDevice d, slots *s, WGPUShaderModule m, WGPUStringView name, int32_t stage) {
  size_t length = name.length == WGPU_STRLEN ? strlen(name.data) : name.length;
  uint8_t used[WGSL_MOST] = {0};
  if (!wgsl_uses(m->source, name.data, length, stage, used)) {
    refuse(d, "the shader has no %s function %.*s",
           stage == WGSL_VERTEX ? "@vertex" : stage == WGSL_FRAGMENT ? "@fragment" : "@compute", (int)length, name.data);
    return 0;
  }
  for (int32_t i = 0; i < m->source->resources; i++) if (used[i]) s->at[s->count++] = m->source->resource[i];
  return 1;
}
static const char *target_wrong(const WGPUColorTargetState *t) {
  int32_t f = find(t->format);
  if (!formats[f].bytes || formats[f].depth) return "no colour format";
  if (t->blend && !formats[f].blends) return "a format that can't be blended";
  return NULL;
}
static WGPURenderPipeline none_DeviceCreateRenderPipeline(WGPUDevice d, const WGPURenderPipelineDescriptor *p) {
  if (!alive(d)) return NULL;
  WGPURenderPipeline r = object(sizeof *r, d);
  r->slots = object(sizeof *r->slots, d);
  r->samples = p->multisample.count;
  int ok = add(d, r->slots, p->vertex.module, p->vertex.entryPoint, WGSL_VERTEX);
  if (ok && p->fragment) {
    ok = add(d, r->slots, p->fragment->module, p->fragment->entryPoint, WGSL_FRAGMENT);
    r->colors = (int32_t)p->fragment->targetCount;
    for (int32_t i = 0; ok && i < r->colors; i++) {
      const char *why = target_wrong(&p->fragment->targets[i]);
      r->color[i] = p->fragment->targets[i].format;
      if (why) { refuse(d, "target %d: %s: %s", i, why, FORMAT(r->color[i]).name); ok = 0; }
    }
  }
  const WGPUDepthStencilState *z = p->depthStencil;
  if (ok && z) {
    r->depth = z->format;
    int still = z->stencilFront.compare == WGPUCompareFunction_Always && z->stencilBack.compare == WGPUCompareFunction_Always;
    for (int i = 0; i < 2; i++) {
      const WGPUStencilFaceState *f = i ? &z->stencilBack : &z->stencilFront;
      still &= f->failOp == WGPUStencilOperation_Keep && f->depthFailOp == WGPUStencilOperation_Keep && f->passOp == WGPUStencilOperation_Keep;
    }
    if (!FORMAT(z->format).depth) { refuse(d, "%s is no depth format", FORMAT(z->format).name); ok = 0; }
    else if (!still && !FORMAT(z->format).stencil) { refuse(d, "%s has no stencil", FORMAT(z->format).name); ok = 0; }
  }
  if (ok && r->samples != 1 && r->samples != 4) { refuse(d, "%u samples: 1 or 4", r->samples); ok = 0; }
  if (ok && !r->colors && !z) { refuse(d, "a pipeline that draws into nothing"); ok = 0; }
  if (!ok) {
    slots_release(r->slots);
    free(r);
    return NULL;
  }
  say(NULL, "pipeline %s%s", p->vertex.entryPoint.data, name_of(p->label).text);
  return r;
}
static void none_RenderPipelineRelease(WGPURenderPipeline p) {
  if (!last(p)) return;
  slots_release(p->slots);
  free(p);
}
static WGPUComputePipeline none_DeviceCreateComputePipeline(WGPUDevice d, const WGPUComputePipelineDescriptor *p) {
  if (!alive(d)) return NULL;
  slots *s = object(sizeof *s, d);
  if (!add(d, s, p->compute.module, p->compute.entryPoint, WGSL_COMPUTE)) {
    slots_release(s);
    return NULL;
  }
  WGPUComputePipeline c = object(sizeof *c, d);
  c->slots = s;
  say(NULL, "pipeline %s%s", p->compute.entryPoint.data, name_of(p->label).text);
  return c;
}
static void none_ComputePipelineRelease(WGPUComputePipeline p) {
  if (!last(p)) return;
  slots_release(p->slots);
  free(p);
}
static WGPUBindGroupLayout layout_of(WGPUDevice d, slots *s, uint32_t group) {
  if (!alive(d)) return NULL;
  WGPUBindGroupLayout l = object(sizeof *l, d);
  l->slots = keep(s);
  l->group = (int32_t)group;
  return l;
}
static WGPUBindGroupLayout none_RenderPipelineGetBindGroupLayout(WGPURenderPipeline p, uint32_t group) {
  return layout_of(p->h.device, p->slots, group);
}
static WGPUBindGroupLayout none_ComputePipelineGetBindGroupLayout(WGPUComputePipeline p, uint32_t group) {
  return layout_of(p->h.device, p->slots, group);
}
static void none_BindGroupLayoutRelease(WGPUBindGroupLayout l) {
  if (!last(l)) return;
  slots_release(l->slots);
  free(l);
}
static int by_constant(const slots *s) {
  for (int32_t i = 0; i < s->count; i++) if (s->at[i].group < 0 || s->at[i].binding < 0) return 1;
  return 0;
}
// Why the resource can't be what the shader says it is, or NULL.
static const char *misfit(const WGPUBindGroupEntry *e, const wgsl_resource *r) {
  switch (r->kind) {
    case WGSL_STORAGE:
    case WGSL_UNIFORM:
      if (!e->buffer) return "the shader has a buffer there";
      if (!(e->buffer->usage & (r->kind == WGSL_UNIFORM ? WGPUBufferUsage_Uniform : WGPUBufferUsage_Storage))) {
        return r->kind == WGSL_UNIFORM ? "the buffer is not for BufferUse.Uniform" : "the buffer is not for BufferUse.Storage";
      }
      if (e->offset % 256) return "the buffer's offset is no multiple of 256";
      if (!e->size || !fits(e->buffer, e->offset, e->size)) return "a part outside the buffer";
      return NULL;
    case WGSL_SAMPLER:
    case WGSL_COMPARISON:
      if (!e->sampler) return "the shader has a sampler there";
      if (e->sampler->compares != (r->kind == WGSL_COMPARISON)) return "one of sampler and shader compares, the other doesn't";
      return NULL;
  }
  static const WGPUTextureViewDimension shapes[] = {WGPUTextureViewDimension_2D, WGPUTextureViewDimension_2DArray,
                                                    WGPUTextureViewDimension_Cube, WGPUTextureViewDimension_CubeArray, 0};
  if (!e->textureView) return "the shader has a texture there";
  WGPUTexture t = e->textureView->texture;
  if (!(t->usage & (r->kind == WGSL_TEXTURE ? WGPUTextureUsage_TextureBinding : WGPUTextureUsage_StorageBinding))) {
    return r->kind == WGSL_TEXTURE ? "the texture is not for TextureUse.Sampled" : "the texture is not for TextureUse.Storage";
  }
  if (e->textureView->dimension != shapes[r->shape]) return "the texture's shape is not the shader's";
  if ((t->samples > 1) != r->many) return "one of texture and shader has several samples, the other hasn't";
  if (r->depth && !FORMAT(t->format).depth) return "the shader has a depth texture there";
  return NULL;
}
static WGPUDevice owner(const WGPUBindGroupEntry *e) {
  return e->buffer ? e->buffer->h.device : e->sampler ? e->sampler->h.device : e->textureView->h.device;
}
static WGPUBindGroup none_DeviceCreateBindGroup(WGPUDevice d, const WGPUBindGroupDescriptor *p) {
  if (!alive(d) || !p->layout) return NULL;
  slots *s = p->layout->slots;
  int32_t group = p->layout->group;
  if (p->layout->h.device != d) { refuse(d, "the pipeline is another device's"); return NULL; }
  for (size_t k = 0; k < p->entryCount; k++) {
    const WGPUBindGroupEntry *e = &p->entries[k];
    if (owner(e) != d) { refuse(d, "@binding(%u) is another device's", e->binding); return NULL; }
    const char *why = by_constant(s) ? NULL : "what draws or computes with the pipeline doesn't use it";
    for (int32_t i = 0; i < s->count; i++) {
      if (s->at[i].group == group && s->at[i].binding == (int32_t)e->binding && !(why = misfit(e, &s->at[i]))) break;
    }
    if (why) { refuse(d, "@group(%d) @binding(%u): %s", group, e->binding, why); return NULL; }
  }
  for (int32_t i = 0; i < s->count; i++) {
    int given = s->at[i].group != group || s->at[i].binding < 0;
    for (size_t k = 0; k < p->entryCount; k++) given |= p->entries[k].binding == (uint32_t)s->at[i].binding;
    if (!given) {
      refuse(d, "@group(%d) @binding(%d), %s, is missing", group, s->at[i].binding, s->at[i].name);
      return NULL;
    }
  }
  WGPUBindGroup g = object(sizeof *g, d);
  g->slots = keep(s);
  g->group = group;
  for (size_t k = 0; k < p->entryCount; k++) { // 16 at most: wgpu.c
    const WGPUBindGroupEntry *e = &p->entries[k];
    g->holds[g->count].buffer = e->buffer ? keep(e->buffer) : NULL;
    g->holds[g->count++].view = e->textureView ? keep(e->textureView) : NULL;
  }
  return g;
}
static void none_BindGroupRelease(WGPUBindGroup g) {
  if (!last(g)) return;
  slots_release(g->slots);
  for (int32_t i = 0; i < g->count; i++) {
    if (g->holds[i].buffer) none_BufferRelease(g->holds[i].buffer);
    if (g->holds[i].view) none_TextureViewRelease(g->holds[i].view);
  }
  free(g);
}

// Recording.

static WGPUCommandEncoder none_DeviceCreateCommandEncoder(WGPUDevice d, const WGPUCommandEncoderDescriptor *p) {
  (void)p;
  alive(d);
  return object(sizeof(struct WGPUCommandEncoderImpl), d);
}
static void none_CommandEncoderRelease(WGPUCommandEncoder e) {
  if (!last(e)) return;
  for (int32_t i = 0; i < e->count; i++) none_TextureViewRelease(e->draws[i]);
  free(e->draws);
  free(e->calls.at);
  free(e);
}
static WGPUCommandBuffer none_CommandEncoderFinish(WGPUCommandEncoder e, const WGPUCommandBufferDescriptor *p) {
  (void)p;
  WGPUCommandBuffer c = object(sizeof *c, e->h.device);
  if (!alive(e->h.device)) return c;
  if (e->error[0]) {
    report(e->h.device, e->error);
    return c;
  }
  c->calls = e->calls;
  e->calls = (text){0};
  return c;
}
static void none_CommandBufferRelease(WGPUCommandBuffer c) {
  if (!last(c)) return;
  free(c->calls.at);
  free(c);
}
static void none_QueueSubmit(WGPUQueue q, size_t count, const WGPUCommandBuffer *all) {
  if (!alive(q->h.device)) return;
  if (!count) { // of what was only written
    say(NULL, "send");
    return;
  }
  for (size_t i = 0; i < count; i++) if (all[i]->calls.length) record(all[i]->calls.at, all[i]->calls.length);
  say(NULL, "submit");
}
static void none_CommandEncoderCopyBufferToBuffer(WGPUCommandEncoder e, WGPUBuffer from, uint64_t at, WGPUBuffer to,
                                                  uint64_t offset, uint64_t size) {
  WGPUDevice d = e->h.device;
  if (from->h.device != d || to->h.device != d) spoil(e, "the buffer is another device's");
  else if (!(from->usage & WGPUBufferUsage_CopySrc)) spoil(e, "the buffer is not for BufferUse.Read");
  else if (!fits(from, at, size) || !fits(to, offset, size)) spoil(e, "a copy of a part outside the buffer");
  else say(e, "copy buffer %llu+%llu", (unsigned long long)at, (unsigned long long)size);
}
static void none_CommandEncoderCopyTextureToBuffer(WGPUCommandEncoder e, const WGPUTexelCopyTextureInfo *from,
                                                   const WGPUTexelCopyBufferInfo *to, const WGPUExtent3D *s) {
  (void)to; // wgpu.c's own, of the right size
  const char *why = part(e->h.device, from, s, WGPUTextureUsage_CopySrc);
  if (why) spoil(e, "%s", why);
  else say(e, "copy texture %ux%u", s->width, s->height);
}
static void none_CommandEncoderCopyTextureToTexture(WGPUCommandEncoder e, const WGPUTexelCopyTextureInfo *from,
                                                    const WGPUTexelCopyTextureInfo *to, const WGPUExtent3D *s) {
  const char *why = part(e->h.device, from, s, WGPUTextureUsage_CopySrc);
  if (!why) why = part(e->h.device, to, s, WGPUTextureUsage_CopyDst);
  if (!why && from->texture->format != to->texture->format) why = "a copy between two formats";
  if (why) spoil(e, "%s", why);
  else say(e, "copy texture %ux%u", s->width, s->height);
}

// What a pass draws into must be of one size and number of samples.
static void attach(WGPURenderPassEncoder p, WGPUTextureView v, int32_t depth) {
  WGPUCommandEncoder e = p->encoder;
  if (!v || v->h.device != e->h.device) { spoil(e, "a pass on another device's texture"); return; }
  if (e->count == e->room) {
    e->room = e->room ? e->room * 2 : 16;
    e->draws = realloc(e->draws, (size_t)e->room * sizeof *e->draws);
  }
  e->draws[e->count++] = keep(v);
  WGPUTexture t = v->texture;
  uint32_t w = at_level(t->width, v->mip), h = at_level(t->height, v->mip);
  if (!(t->usage & WGPUTextureUsage_RenderAttachment)) spoil(e, "a pass on a texture that is not for TextureUse.Target");
  else if (FORMAT(t->format).depth != depth) spoil(e, "a pass with %s as its %s", FORMAT(t->format).name, depth ? "depth" : "colour");
  else if (v->mips != 1 || v->layers != 1) spoil(e, "a pass on several levels or layers");
  else if (p->width && (w != p->width || h != p->height)) spoil(e, "a pass on %ux%u and %ux%u", p->width, p->height, w, h);
  else if (p->samples && t->samples != p->samples) spoil(e, "a pass on %u and %u samples", p->samples, t->samples);
  p->width = w;
  p->height = h;
  p->samples = t->samples;
}
static WGPURenderPassEncoder none_CommandEncoderBeginRenderPass(WGPUCommandEncoder e, const WGPURenderPassDescriptor *d) {
  WGPURenderPassEncoder p = object(sizeof *p, e->h.device);
  p->encoder = keep(e);
  p->colors = (int32_t)d->colorAttachmentCount;
  for (int32_t i = 0; i < p->colors; i++) {
    const WGPURenderPassColorAttachment *c = &d->colorAttachments[i];
    attach(p, c->view, 0);
    if (!c->view) continue;
    WGPUTexture t = c->view->texture;
    p->color[i] = t->format;
    if (!c->resolveTarget) continue;
    WGPUTexture r = c->resolveTarget->texture;
    if (t->samples != 4 || r->samples != 1) spoil(e, "only 4 samples are resolved, to 1");
    else if (r->format != t->format || at_level(r->width, c->resolveTarget->mip) != p->width || at_level(r->height, c->resolveTarget->mip) != p->height) spoil(e, "resolved into another format or size");
    else if (!(r->usage & WGPUTextureUsage_RenderAttachment)) spoil(e, "resolved into a texture that is not for TextureUse.Target");
  }
  if (d->depthStencilAttachment) {
    attach(p, d->depthStencilAttachment->view, 1);
    if (d->depthStencilAttachment->view) p->depth = d->depthStencilAttachment->view->texture->format;
  }
  if (!p->colors && !d->depthStencilAttachment) spoil(e, "a pass that draws into nothing");
  const WGPURenderPassDepthStencilAttachment *z = d->depthStencilAttachment;
  int stencil = z && z->view && FORMAT(z->view->texture->format).stencil;
  int dropped = z && z->depthStoreOp == WGPUStoreOp_Discard && (!stencil || z->stencilStoreOp == WGPUStoreOp_Discard);
  say(e, "pass %ux%u%s%s", p->width, p->height, name_of(d->label).text, dropped ? ", depth dropped" : "");
  return p;
}
static void none_RenderPassEncoderSetPipeline(WGPURenderPassEncoder p, WGPURenderPipeline pipeline) {
  WGPUCommandEncoder e = p->encoder;
  int same = pipeline->colors == p->colors && pipeline->depth == p->depth && pipeline->samples == p->samples;
  for (int32_t i = 0; same && i < p->colors; i++) same = pipeline->color[i] == p->color[i];
  if (pipeline->h.device != e->h.device) spoil(e, "the pipeline is another device's");
  else if (!same) spoil(e, "the pipeline's formats or samples are not the pass's: colour %s and %s, depth %s and %s, samples %u and %u",
                        FORMAT(pipeline->color[0]).name, FORMAT(p->color[0]).name, FORMAT(pipeline->depth).name,
                        FORMAT(p->depth).name, pipeline->samples, p->samples);
  none_RenderPipelineRelease(p->pipeline);
  p->pipeline = keep(pipeline);
  say(e, "use pipeline");
}
static void set_group(WGPUCommandEncoder e, WGPUBindGroup *groups, uint32_t i, WGPUBindGroup g) {
  if (i >= MOST_GROUPS) { spoil(e, "@group(%u): at most %d", i, MOST_GROUPS); return; }
  if (g->h.device != e->h.device) spoil(e, "the bindings are another device's");
  none_BindGroupRelease(groups[i]);
  groups[i] = keep(g);
  say(e, "bind %u", i);
}
static void none_RenderPassEncoderSetBindGroup(WGPURenderPassEncoder p, uint32_t i, WGPUBindGroup g, size_t n, const uint32_t *offsets) {
  (void)n; (void)offsets;
  set_group(p->encoder, p->group, i, g);
}
// Whether everything the shader uses is bound, by the pipeline's own bindings.
static void bound(WGPUCommandEncoder e, const slots *s, WGPUBindGroup *groups) {
  for (int32_t i = 0; i < s->count; i++) {
    int32_t g = s->at[i].group;
    if (g < 0) continue;
    if (g >= MOST_GROUPS || !groups[g]) { spoil(e, "nothing is bound to @group(%d)", g); return; }
    if (groups[g]->slots != s || groups[g]->group != g) { spoil(e, "@group(%d) has another pipeline's or group's bindings", g); return; }
  }
}
static void ready(WGPURenderPassEncoder p) {
  if (p->pipeline) bound(p->encoder, p->pipeline->slots, p->group);
  else spoil(p->encoder, "drawing without a pipeline");
}
static void none_RenderPassEncoderSetScissorRect(WGPURenderPassEncoder p, uint32_t x, uint32_t y, uint32_t w, uint32_t h) {
  if ((uint64_t)x + w > p->width || (uint64_t)y + h > p->height) spoil(p->encoder, "a scissor of %ux%u at %u,%u in a pass of %ux%u", w, h, x, y, p->width, p->height);
  say(p->encoder, "scissor %u,%u %ux%u", x, y, w, h);
}
static void none_RenderPassEncoderSetViewport(WGPURenderPassEncoder p, float x, float y, float w, float h, float near, float far) {
  if (!(w >= 0 && h >= 0 && w <= MOST_SIDE && h <= MOST_SIDE && near >= 0 && far <= 1 && near <= far)) {
    spoil(p->encoder, "a viewport of %gx%g, depths %g to %g", w, h, near, far);
  }
  say(p->encoder, "viewport %g,%g %gx%g", x, y, w, h);
}
static void none_RenderPassEncoderSetStencilReference(WGPURenderPassEncoder p, uint32_t r) { say(p->encoder, "stencil %u", r); }
static void none_RenderPassEncoderSetIndexBuffer(WGPURenderPassEncoder p, WGPUBuffer b, WGPUIndexFormat f, uint64_t offset, uint64_t size) {
  if (b->h.device != p->encoder->h.device) spoil(p->encoder, "the buffer is another device's");
  else if (!(b->usage & WGPUBufferUsage_Index)) spoil(p->encoder, "the buffer is not for BufferUse.Index");
  else if (!fits(b, offset, size)) spoil(p->encoder, "a part outside the buffer");
  p->indices = size / (f == WGPUIndexFormat_Uint32 ? 4 : 2);
  say(p->encoder, "indices");
}
static void none_RenderPassEncoderDraw(WGPURenderPassEncoder p, uint32_t n, uint32_t instances, uint32_t first, uint32_t from) {
  ready(p);
  say(p->encoder, "draw %u %u %u %u", n, instances, first, from);
}
static void none_RenderPassEncoderDrawIndexed(WGPURenderPassEncoder p, uint32_t n, uint32_t instances, uint32_t first, int32_t base, uint32_t from) {
  ready(p);
  if ((uint64_t)first + n > p->indices) spoil(p->encoder, "%u indices from %u of %llu", n, first, (unsigned long long)p->indices);
  say(p->encoder, "draw indexed %u %u %u %d %u", n, instances, first, base, from);
}
static void none_RenderPassEncoderEnd(WGPURenderPassEncoder p) { say(p->encoder, "end"); }
static void groups_release(WGPUBindGroup *groups) {
  for (int i = 0; i < MOST_GROUPS; i++) none_BindGroupRelease(groups[i]);
}
static void none_RenderPassEncoderRelease(WGPURenderPassEncoder p) {
  if (!last(p)) return;
  none_RenderPipelineRelease(p->pipeline);
  groups_release(p->group);
  none_CommandEncoderRelease(p->encoder);
  free(p);
}
static WGPUComputePassEncoder none_CommandEncoderBeginComputePass(WGPUCommandEncoder e, const WGPUComputePassDescriptor *d) {
  WGPUComputePassEncoder p = object(sizeof *p, e->h.device);
  p->encoder = keep(e);
  say(e, "compute%s", name_of(d->label).text);
  return p;
}
static void none_ComputePassEncoderSetPipeline(WGPUComputePassEncoder p, WGPUComputePipeline pipeline) {
  if (pipeline->h.device != p->encoder->h.device) spoil(p->encoder, "the pipeline is another device's");
  none_ComputePipelineRelease(p->pipeline);
  p->pipeline = keep(pipeline);
  say(p->encoder, "use pipeline");
}
static void none_ComputePassEncoderSetBindGroup(WGPUComputePassEncoder p, uint32_t i, WGPUBindGroup g, size_t n, const uint32_t *offsets) {
  (void)n; (void)offsets;
  set_group(p->encoder, p->group, i, g);
}
static void none_ComputePassEncoderDispatchWorkgroups(WGPUComputePassEncoder p, uint32_t x, uint32_t y, uint32_t z) {
  if (p->pipeline) bound(p->encoder, p->pipeline->slots, p->group);
  else spoil(p->encoder, "computing without a pipeline");
  if (x > 65535 || y > 65535 || z > 65535) spoil(p->encoder, "%ux%ux%u workgroups: at most 65535 each way", x, y, z);
  say(p->encoder, "dispatch %u %u %u", x, y, z);
}
static void none_ComputePassEncoderEnd(WGPUComputePassEncoder p) { say(p->encoder, "end"); }
static void none_ComputePassEncoderRelease(WGPUComputePassEncoder p) {
  if (!last(p)) return;
  none_ComputePipelineRelease(p->pipeline);
  groups_release(p->group);
  none_CommandEncoderRelease(p->encoder);
  free(p);
}

// Surfaces: always there to draw to. wgpu.c has checked the size, and asks for one frame at a time.

static WGPUSurface none_InstanceCreateSurface(WGPUInstance i, const WGPUSurfaceDescriptor *d) {
  (void)i; (void)d;
  return object(sizeof(struct WGPUSurfaceImpl), NULL);
}
static WGPUStatus none_SurfaceGetCapabilities(WGPUSurface s, WGPUAdapter a, WGPUSurfaceCapabilities *c) {
  static const WGPUCompositeAlphaMode modes[] = {WGPUCompositeAlphaMode_Opaque, WGPUCompositeAlphaMode_Premultiplied,
                                                 WGPUCompositeAlphaMode_Unpremultiplied};
  (void)s; (void)a;
  c->alphaModes = modes;
  c->alphaModeCount = sizeof modes / sizeof *modes;
  return WGPUStatus_Success;
}
static void none_SurfaceCapabilitiesFreeMembers(WGPUSurfaceCapabilities c) { (void)c; }
static void none_SurfaceConfigure(WGPUSurface s, const WGPUSurfaceConfiguration *c) {
  if (!alive(c->device)) return;
  // As Direct3D does, where wgpu ends the process for it.
  if (s->frames) {
    refuse(c->device, "a surface is sized while something holds a frame of it");
    return;
  }
  s->h.device = c->device;
  s->width = c->width;
  s->height = c->height;
  s->format = c->format;
  say(NULL, "surface %ux%u%s", c->width, c->height, c->alphaMode ? ", see-through" : "");
}
static void none_SurfaceGetCurrentTexture(WGPUSurface s, WGPUSurfaceTexture *out) {
  WGPUTexture t = object(sizeof *t, s->h.device);
  *t = (struct WGPUTextureImpl){.h = {1, s->h.device}, .width = s->width, .height = s->height, .layers = 1, .mips = 1,
                                .samples = 1, .format = s->format, .usage = WGPUTextureUsage_RenderAttachment, .surface = keep(s)};
  s->frame = t;
  s->frames++;
  out->texture = t;
  out->status = WGPUSurfaceGetCurrentTextureStatus_SuccessOptimal;
}
static WGPUStatus none_SurfacePresent(WGPUSurface s) {
  if (!s->frame) return WGPUStatus_Error;
  s->frame = NULL;
  say(NULL, "present");
  return WGPUStatus_Success;
}

// No clock: `AdapterHasFeature` says so, and nobody asks for the time.

static WGPUQuerySet none_DeviceCreateQuerySet(WGPUDevice d, const WGPUQuerySetDescriptor *p) { (void)d; (void)p; return NULL; }
static void none_QuerySetRelease(WGPUQuerySet s) { (void)s; }
static void none_CommandEncoderResolveQuerySet(WGPUCommandEncoder e, WGPUQuerySet s, uint32_t first, uint32_t n, WGPUBuffer b, uint64_t at) {
  (void)e; (void)s; (void)first; (void)n; (void)b; (void)at;
}
static float none_QueueGetTimestampPeriod(WGPUQueue q) { (void)q; return 1; }

void vgpu_none(vgpu_functions *w) {
#define FILL(name) w->name = none_##name;
  FUNCTIONS(FILL)
#undef FILL
  w->DevicePoll = none_DevicePoll;
  w->QueueGetTimestampPeriod = none_QueueGetTimestampPeriod;
  w->DeviceGetNativeMetalDevice = NULL;
}
