// What WebGPU has no function for: how much GPU memory the process holds, a window's layer that never
// keeps the thread, and layers of no window for tests.
#import <Metal/Metal.h>
#import <QuartzCore/QuartzCore.h>
#include <dlfcn.h>
#include <time.h>

#include "../gpu.h"
#include "../os.h"

static const char *const beside[] = {"@executable_path/libwgpu_native.dylib",
                                     "@executable_path/../Frameworks/libwgpu_native.dylib"};
void *vgpu_os_open(const char *path) {
  if (path[0]) return dlopen(path, RTLD_NOW | RTLD_LOCAL);
  void *lib = NULL;
  for (size_t i = 0; !lib && i < sizeof beside / sizeof *beside; i++) lib = dlopen(beside[i], RTLD_NOW | RTLD_LOCAL);
  return lib;
}
void *vgpu_os_find(void *library, const char *name) { return dlsym(library, name); }
const char *vgpu_os_why(void) {
  const char *why = dlerror();
  return why ? why : "";
}
WGPUInstanceBackend vgpu_os_backends(void) { return WGPUInstanceBackend_Primary; }

WGPUSurface vgpu_os_surface(const vgpu_functions *w, WGPUInstance instance, void *handle) {
  WGPUSurfaceSourceMetalLayer src = {.chain = {.sType = WGPUSType_SurfaceSourceMetalLayer}, .layer = handle};
  WGPUSurfaceDescriptor d = {.nextInChain = &src.chain};
  return w->InstanceCreateSurface(instance, &d);
}

// wgpu's word for a layer that isn't opaque. macOS takes the colours in one as premultiplied all the same.
WGPUCompositeAlphaMode vgpu_os_clear(void) { return WGPUCompositeAlphaMode_Unpremultiplied; }

int64_t vgpu_os_memory(void *metal) { return (int64_t)((id<MTLDevice>)metal).currentAllocatedSize; }

// A layer gives no drawable while its window is hidden, which wgpu tells.
int32_t vgpu_os_visible(void *layer) {
  (void)layer;
  return 1;
}
int32_t vgpu_os_one_surface(void) { return 0; }
int32_t vgpu_os_second_surface(const char *driver) {
  (void)driver;
  return 1;
}
int32_t vgpu_os_presentable(void *layer, char *why, size_t size) {
  (void)layer, (void)why, (void)size;
  return 1;
}

// wgpu makes asking for a drawable wait for as long as it takes. With all of them stuck (the display asleep,
// a window just covered) that is for ever; now it gives up after a second, which `vgpu_surface_acquire`
// gives as NULL.
void vgpu_os_configured(void *layer) { ((CAMetalLayer *)layer).allowsNextDrawableTimeout = YES; }
// A layer's drawables have the size they are given, whatever its own is.
void vgpu_os_sizing(void *layer, int32_t width, int32_t height) { (void)layer, (void)width, (void)height; }

void *vgpu_test_layer(void) { return [[CAMetalLayer alloc] init]; }
int32_t vgpu_test_opaque(void *layer) { return ((CAMetalLayer *)layer).opaque; }
int32_t vgpu_test_gives_up(void *layer) { return ((CAMetalLayer *)layer).allowsNextDrawableTimeout; }

void vgpu_os_nap(void) {
  struct timespec t = {0, 100000};
  nanosleep(&t, NULL);
}

// Neither can be asked, nor done.
void vgpu_os_watch(const char *adapter) { (void)adapter; }
int32_t vgpu_os_removed(char *why, size_t size) {
  (void)why; (void)size;
  return 0;
}
int32_t vgpu_test_remove(void) { return 0; }
