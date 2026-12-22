// What WebGPU has no function for: how much GPU memory the process holds.
#import <Metal/Metal.h>

int64_t vgpu_metal_memory(void *device);
int64_t vgpu_metal_memory(void *device) { return (int64_t)((id<MTLDevice>)device).currentAllocatedSize; }
