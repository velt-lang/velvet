// The functions of wgpu-native that wgpu.c calls: from the library, or none/'s in its place.
#ifndef VGPU_FUNCTIONS_H
#define VGPU_FUNCTIONS_H

#include <stdint.h>

#include "include/webgpu/wgpu.h"

#define FUNCTIONS(X) \
  X(CreateInstance) X(InstanceRequestAdapter) X(AdapterRequestDevice) X(AdapterGetInfo) \
  X(AdapterInfoFreeMembers) X(DeviceGetQueue) X(DeviceCreateBuffer) X(QueueWriteBuffer) \
  X(BufferMapAsync) X(BufferGetConstMappedRange) X(BufferUnmap) X(BufferRelease) \
  X(DeviceCreateTexture) X(TextureCreateView) X(QueueWriteTexture) X(TextureRelease) \
  X(TextureViewRelease) X(DeviceCreateSampler) X(SamplerRelease) X(DeviceCreateShaderModule) \
  X(ShaderModuleRelease) X(DeviceCreateRenderPipeline) X(RenderPipelineRelease) \
  X(RenderPipelineGetBindGroupLayout) X(DeviceCreateComputePipeline) X(ComputePipelineRelease) \
  X(ComputePipelineGetBindGroupLayout) X(BindGroupLayoutRelease) X(DeviceCreateBindGroup) \
  X(BindGroupRelease) X(InstanceCreateSurface) X(SurfaceConfigure) X(SurfaceGetCurrentTexture) \
  X(SurfaceGetCapabilities) X(SurfaceCapabilitiesFreeMembers) X(SurfacePresent) X(SurfaceRelease) X(DeviceCreateCommandEncoder) X(CommandEncoderBeginRenderPass) \
  X(CommandEncoderBeginComputePass) X(CommandEncoderCopyTextureToTexture) \
  X(CommandEncoderCopyTextureToBuffer) X(CommandEncoderCopyBufferToBuffer) X(CommandEncoderFinish) \
  X(CommandEncoderRelease) X(CommandBufferRelease) X(QueueSubmit) X(RenderPassEncoderSetPipeline) \
  X(RenderPassEncoderSetBindGroup) X(RenderPassEncoderSetScissorRect) X(RenderPassEncoderSetIndexBuffer) \
  X(RenderPassEncoderDraw) X(RenderPassEncoderDrawIndexed) X(RenderPassEncoderDrawIndexedIndirect) X(RenderPassEncoderEnd) \
  X(RenderPassEncoderRelease) X(ComputePassEncoderSetPipeline) X(ComputePassEncoderSetBindGroup) \
  X(ComputePassEncoderDispatchWorkgroups) X(ComputePassEncoderDispatchWorkgroupsIndirect) X(ComputePassEncoderEnd) X(ComputePassEncoderRelease) \
  X(TextureAddRef) X(RenderPassEncoderSetViewport) X(RenderPassEncoderSetStencilReference) \
  X(AdapterHasFeature) X(AdapterGetLimits) X(AdapterRelease) X(DeviceGetLimits) \
  X(DeviceDestroy) X(DeviceAddRef) X(DeviceRelease) X(QueueRelease) X(QueueOnSubmittedWorkDone) X(DeviceCreateQuerySet) X(QuerySetRelease) \
  X(CommandEncoderResolveQuerySet) X(DeviceCreateBindGroupLayout) X(DeviceCreatePipelineLayout) X(PipelineLayoutRelease)

// In one group: the textures of a shader (64 at most) and the rest.
enum { MOST_BINDINGS = 96 };

typedef struct vgpu_functions {
#define FIELD(name) WGPUProc##name name;
  FUNCTIONS(FIELD)
#undef FIELD
  float (*QueueGetTimestampPeriod)(WGPUQueue); // as the next, wgpu's own
  WGPUBool (*DevicePoll)(WGPUDevice, WGPUBool, const WGPUSubmissionIndex *);
  void *(*DeviceGetNativeMetalDevice)(WGPUDevice); // NULL: there is none
} vgpu_functions;

// none/: a GPU that checks and writes down what it is told, and does nothing.
void vgpu_none(vgpu_functions *w);
const char *vgpu_none_calls(void); // since it was last asked, a line each; good until the next time
int64_t vgpu_none_memory(void);    // what is not freed yet

#endif
