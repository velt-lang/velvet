// The GPU that isn't there (VELVET_GPU=none), between its files: its objects, what it writes down and how it refuses.
// Its functions stand in for wgpu-native's, by their names (`none_<name>`, functions.h).
#ifndef VGPU_NONE_H
#define VGPU_NONE_H

#include <stdlib.h>
#include <string.h>

#include "../functions.h"
#include "../wgsl.h"

// WebGPU's default limits, but for the textures of a shader: wgpu.c asks for more of those where there are more, as here.
enum { MOST_SIDE = 8192, MOST_LAYERS = 256, MOST_BUFFER = 268435456, MOST_GROUPS = 4, MOST_COLORS = 8, MOST_STORAGE = 8,
       MOST_TEXTURES = 64, LEAST_TEXTURES = 16, MOST_IN_ARRAY = 1024 };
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
  uint32_t textures, in_array; // that a shader may have in slots, and in an array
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
struct WGPUPipelineLayoutImpl { head h; };
struct WGPUBindGroupImpl {
  head h;
  slots *slots;
  int32_t group, count;
  struct { WGPUBuffer buffer; WGPUTextureView view, *list; size_t many; } holds[MOST_BINDINGS]; // as wgpu does, until it is released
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

// wgpu-native's functions, as this GPU has them.
#define DECLARE(name) extern __typeof__(*(WGPUProc##name)0) none_##name;
FUNCTIONS(DECLARE)
#undef DECLARE
WGPUBool none_DevicePoll(WGPUDevice d, WGPUBool wait, const WGPUSubmissionIndex *i);

// calls.c: what it was told, and what was wrong with it.

extern _Atomic int64_t none_live; // bytes of buffers and textures
void none_record(const char *s, size_t n);
// Into the encoder's calls, which count when they are submitted; without one, at once.
void none_say(WGPUCommandEncoder e, const char *format, ...) __attribute__((format(printf, 2, 3)));
// " name" of what has one, else nothing.
typedef struct { char text[70]; } named;
named none_name_of(WGPUStringView label);
void none_report(WGPUDevice d, const char *message);
void none_refuse(WGPUDevice d, const char *format, ...) __attribute__((format(printf, 2, 3)));
// What is wrong while recording is told when it is finished, as WebGPU does.
void none_spoil(WGPUCommandEncoder e, const char *format, ...) __attribute__((format(printf, 2, 3)));
// Whether the device is there still; who asked for it is told when it isn't.
int none_alive(WGPUDevice d);

// Objects, which are counted.

// A new one of `size` bytes, all 0 but its head.
void *none_object(size_t size, WGPUDevice d);
static inline void *keep(void *o) {
  ((head *)o)->refs++;
  return o;
}
// Whether that was the last one.
static inline int last(void *o) { return o && --((head *)o)->refs == 0; }

static inline WGPUStringView view(const char *s) { return (WGPUStringView){s, strlen(s)}; }
static inline int fits(WGPUBuffer b, uint64_t offset, uint64_t size) { return offset <= b->size && size <= b->size - offset; }
static inline uint32_t at_level(uint32_t side, uint32_t mip) { return side >> mip > 1 ? side >> mip : 1; }

// textures.c

extern const struct none_format { WGPUTextureFormat format; const char *name; uint32_t bytes; int32_t depth, stencil, blends; } none_formats[];
// The format's place in `none_formats`; the last one's for what isn't there.
int32_t none_find(WGPUTextureFormat f);
#define FORMAT(f) (none_formats[none_find(f)])
// Why this part of a texture can't be copied from or to, or NULL.
const char *none_part(WGPUDevice d, const WGPUTexelCopyTextureInfo *i, const WGPUExtent3D *s, WGPUTextureUsage use);

#endif
