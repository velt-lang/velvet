// What WebGPU has no function for: how much GPU memory the process holds, a window's layer that never
// keeps the thread, and layers of no window for tests.
#import <Metal/Metal.h>
#import <QuartzCore/QuartzCore.h>

#include "../gpu.h"
#include "../os.h"

const char *const vgpu_os_libraries[] = {"@executable_path/libwgpu_native.dylib",
                                         "@executable_path/../Frameworks/libwgpu_native.dylib", NULL};

WGPUSurface vgpu_os_surface(const vgpu_functions *w, WGPUInstance instance, void *handle) {
  WGPUSurfaceSourceMetalLayer src = {.chain = {.sType = WGPUSType_SurfaceSourceMetalLayer}, .layer = handle};
  WGPUSurfaceDescriptor d = {.nextInChain = &src.chain};
  return w->InstanceCreateSurface(instance, &d);
}

int64_t vgpu_os_memory(void *metal) { return (int64_t)((id<MTLDevice>)metal).currentAllocatedSize; }

// wgpu makes asking for a drawable wait for as long as it takes. With all of them stuck (the display asleep,
// a window just covered) that is for ever; now it gives up after a second, which `vgpu_surface_acquire`
// gives as NULL.
void vgpu_os_configured(void *layer) { ((CAMetalLayer *)layer).allowsNextDrawableTimeout = YES; }

void *vgpu_test_layer(void) { return [[CAMetalLayer alloc] init]; }
int32_t vgpu_test_gives_up(void *layer) { return ((CAMetalLayer *)layer).allowsNextDrawableTimeout; }
