// What WebGPU has no function for: how much GPU memory the process holds, a window's layer that never
// keeps the thread, and layers of no window for tests.
#import <Metal/Metal.h>
#import <QuartzCore/QuartzCore.h>

int64_t vgpu_metal_memory(void *device);
int64_t vgpu_metal_memory(void *device) { return (int64_t)((id<MTLDevice>)device).currentAllocatedSize; }

// wgpu makes asking for a drawable wait for as long as it takes. With all of them stuck (the display asleep,
// a window just covered) that is for ever; now it gives up after a second, which `vgpu_surface_acquire`
// gives as NULL.
void vgpu_metal_layer(void *layer);
void vgpu_metal_layer(void *layer) { ((CAMetalLayer *)layer).allowsNextDrawableTimeout = YES; }

void *vgpu_test_layer(void);
void *vgpu_test_layer(void) { return [[CAMetalLayer alloc] init]; }
int32_t vgpu_test_gives_up(void *layer);
int32_t vgpu_test_gives_up(void *layer) { return ((CAMetalLayer *)layer).allowsNextDrawableTimeout; }
