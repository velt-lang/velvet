// A GPU that isn't there (VELVET_GPU=none), in wgpu-native's place behind wgpu.c: what it is told is checked
// by WebGPU's rules, as far as velvet can break them, and written down (`vgpu_none_calls`); nothing is
// drawn, no contents are kept, and reading back is an error. Of shaders it knows what wgsl.h finds.
// Here: the device and its queue, surfaces, and all functions together (`vgpu_none`).
#include "none.h"

WGPUInstance none_CreateInstance(const WGPUInstanceDescriptor *p) {
  (void)p;
  return none_object(sizeof(struct WGPUInstanceImpl), NULL);
}
WGPUFuture none_InstanceRequestAdapter(WGPUInstance i, const WGPURequestAdapterOptions *o,
                                              WGPURequestAdapterCallbackInfo c) {
  (void)i; (void)o;
  c.callback(WGPURequestAdapterStatus_Success, none_object(sizeof(struct WGPUAdapterImpl), NULL), view(""), c.userdata1,
             c.userdata2);
  return (WGPUFuture){0};
}
WGPUStatus none_AdapterGetInfo(WGPUAdapter a, WGPUAdapterInfo *info) {
  (void)a;
  *info = (WGPUAdapterInfo){.device = view("none (VELVET_GPU=none)")};
  return WGPUStatus_Success;
}
void none_AdapterInfoFreeMembers(WGPUAdapterInfo info) { (void)info; }
WGPUBool none_AdapterHasFeature(WGPUAdapter a, WGPUFeatureName f) {
  (void)a;
  return f == WGPUFeatureName_Float32Filterable || f == (WGPUFeatureName)WGPUNativeFeature_TextureBindingArray ||
         f == (WGPUFeatureName)WGPUNativeFeature_PartiallyBoundBindingArray ||
         f == (WGPUFeatureName)WGPUNativeFeature_SampledTextureAndStorageBufferArrayNonUniformIndexing;
}
WGPUStatus none_AdapterGetLimits(WGPUAdapter a, WGPULimits *l) {
  (void)a;
  l->maxStorageBuffersPerShaderStage = MOST_STORAGE;
  l->maxSampledTexturesPerShaderStage = MOST_TEXTURES;
  if (l->nextInChain) ((WGPUNativeLimits *)(void *)l->nextInChain)->maxBindingArrayElementsPerShaderStage = MOST_IN_ARRAY;
  return WGPUStatus_Success;
}
void none_AdapterRelease(WGPUAdapter a) { if (last(a)) free(a); }
WGPUFuture none_AdapterRequestDevice(WGPUAdapter a, const WGPUDeviceDescriptor *p, WGPURequestDeviceCallbackInfo c) {
  (void)a;
  WGPUDevice d = none_object(sizeof *d, NULL);
  d->on_lost = p->deviceLostCallbackInfo;
  d->on_error = p->uncapturedErrorCallbackInfo;
  d->queue = none_object(sizeof *d->queue, d);
  uint32_t asked = p->requiredLimits ? p->requiredLimits->maxSampledTexturesPerShaderStage : WGPU_LIMIT_U32_UNDEFINED;
  d->textures = asked == WGPU_LIMIT_U32_UNDEFINED ? LEAST_TEXTURES : asked;
  const WGPUNativeLimits *more = p->requiredLimits ? (const WGPUNativeLimits *)(const void *)p->requiredLimits->nextInChain : NULL;
  uint32_t in_array = more ? more->maxBindingArrayElementsPerShaderStage : WGPU_LIMIT_U32_UNDEFINED;
  d->in_array = in_array == WGPU_LIMIT_U32_UNDEFINED ? 0 : in_array;
  const WGPUChainedStruct *x = p->nextInChain;
  while (x && x->sType != (WGPUSType)WGPUSType_DeviceExtras) x = x->next;
  int small = x && ((const WGPUDeviceExtras *)x)->memoryHints == WGPUMemoryHints_MemoryUsage;
  none_say(NULL, "device%s", small ? ", small blocks" : "");
  c.callback(WGPURequestDeviceStatus_Success, d, view(""), c.userdata1, c.userdata2);
  return (WGPUFuture){0};
}
WGPUQueue none_DeviceGetQueue(WGPUDevice d) { return d->queue; }
WGPUStatus none_DeviceGetLimits(WGPUDevice d, WGPULimits *l) {
  l->maxTextureDimension2D = MOST_SIDE;
  l->maxStorageBuffersPerShaderStage = MOST_STORAGE;
  l->maxSampledTexturesPerShaderStage = d->textures;
  return WGPUStatus_Success;
}
void none_DeviceDestroy(WGPUDevice d) { d->destroyed = 1; }
// Objects ask their device whether it is lost, so none goes.
void none_DeviceAddRef(WGPUDevice d) { (void)d; }
void none_DeviceRelease(WGPUDevice d) { (void)d; }
void none_QueueRelease(WGPUQueue q) { (void)q; }
WGPUFuture none_QueueOnSubmittedWorkDone(WGPUQueue q, WGPUQueueWorkDoneCallbackInfo c) {
  (void)q;
  c.callback(WGPUQueueWorkDoneStatus_Success, view(""), c.userdata1, c.userdata2);
  return (WGPUFuture){0};
}

// Surfaces: always there to draw to. wgpu.c has checked the size, and asks for one frame at a time.

WGPUSurface none_InstanceCreateSurface(WGPUInstance i, const WGPUSurfaceDescriptor *d) {
  (void)i; (void)d;
  return none_object(sizeof(struct WGPUSurfaceImpl), NULL);
}
WGPUStatus none_SurfaceGetCapabilities(WGPUSurface s, WGPUAdapter a, WGPUSurfaceCapabilities *c) {
  static const WGPUCompositeAlphaMode modes[] = {WGPUCompositeAlphaMode_Opaque, WGPUCompositeAlphaMode_Premultiplied,
                                                 WGPUCompositeAlphaMode_Unpremultiplied};
  (void)s; (void)a;
  c->alphaModes = modes;
  c->alphaModeCount = sizeof modes / sizeof *modes;
  return WGPUStatus_Success;
}
void none_SurfaceCapabilitiesFreeMembers(WGPUSurfaceCapabilities c) { (void)c; }
void none_SurfaceConfigure(WGPUSurface s, const WGPUSurfaceConfiguration *c) {
  if (!none_alive(c->device)) return;
  // As Direct3D does, where wgpu ends the process for it.
  if (s->frames) {
    none_refuse(c->device, "a surface is sized while something holds a frame of it");
    return;
  }
  s->h.device = c->device;
  s->width = c->width;
  s->height = c->height;
  s->format = c->format;
  none_say(NULL, "surface %ux%u%s", c->width, c->height, c->alphaMode ? ", see-through" : "");
}
void none_SurfaceGetCurrentTexture(WGPUSurface s, WGPUSurfaceTexture *out) {
  WGPUTexture t = none_object(sizeof *t, s->h.device);
  *t = (struct WGPUTextureImpl){.h = {1, s->h.device}, .width = s->width, .height = s->height, .layers = 1, .mips = 1,
                                .samples = 1, .format = s->format, .usage = WGPUTextureUsage_RenderAttachment, .surface = keep(s)};
  s->frame = t;
  s->frames++;
  out->texture = t;
  out->status = WGPUSurfaceGetCurrentTextureStatus_SuccessOptimal;
}
void none_SurfaceRelease(WGPUSurface s) { if (last(s)) free(s); }
WGPUStatus none_SurfacePresent(WGPUSurface s) {
  if (!s->frame) return WGPUStatus_Error;
  s->frame = NULL;
  none_say(NULL, "present");
  return WGPUStatus_Success;
}

// No clock: `AdapterHasFeature` says so, and nobody asks for the time.

WGPUQuerySet none_DeviceCreateQuerySet(WGPUDevice d, const WGPUQuerySetDescriptor *p) { (void)d; (void)p; return NULL; }
void none_QuerySetRelease(WGPUQuerySet s) { (void)s; }
void none_CommandEncoderResolveQuerySet(WGPUCommandEncoder e, WGPUQuerySet s, uint32_t first, uint32_t n, WGPUBuffer b, uint64_t at) {
  (void)e; (void)s; (void)first; (void)n; (void)b; (void)at;
}
float none_QueueGetTimestampPeriod(WGPUQueue q) { (void)q; return 1; }

void vgpu_none(vgpu_functions *w) {
#define FILL(name) w->name = none_##name;
  FUNCTIONS(FILL)
#undef FILL
  w->DevicePoll = none_DevicePoll;
  w->QueueGetTimestampPeriod = none_QueueGetTimestampPeriod;
  w->DeviceGetNativeMetalDevice = NULL;
}
