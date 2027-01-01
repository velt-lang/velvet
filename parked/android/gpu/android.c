// The Android part of the GPU package, as it would lie in packages/gpu/native/android: surfaces of an ANativeWindow, by Vulkan.
#include <android/log.h>
#include <dlfcn.h>
#include <media/NdkImageReader.h>
#include <stddef.h>
#include <stdlib.h>
#include <time.h>

#include "../../../packages/gpu/native/gpu.h"
#include "../../../packages/gpu/native/os.h"
#include "../host/host.h"

void *vgpu_os_open(const char *path) { return dlopen(path, RTLD_NOW | RTLD_LOCAL); }
void *vgpu_os_find(void *library, const char *name) { return dlsym(library, name); }
const char *vgpu_os_why(void) {
  const char *why = dlerror();
  return why ? why : "";
}
// (Not "primary", which has no other on Android anyway: OpenGL ES must never be taken, as it has no compute passes as we use them.)
WGPUInstanceBackend vgpu_os_backends(void) { return WGPUInstanceBackend_Vulkan; }

WGPUSurface vgpu_os_surface(const vgpu_functions *w, WGPUInstance instance, void *handle) {
  const vui_phone_surface *h = handle;
  if (!h->surface) return NULL;
  WGPUSurfaceSourceAndroidNativeWindow window = {.chain = {.sType = WGPUSType_SurfaceSourceAndroidNativeWindow},
                                                 .window = h->surface};
  WGPUSurfaceDescriptor d = {.nextInChain = &window.chain};
  return w->InstanceCreateSurface(instance, &d);
}
int32_t vgpu_os_visible(void *handle) { return ((vui_phone_surface *)handle)->surface != NULL; }

// A window here hides what is behind it: Android's Vulkan says "inherit", so premultiplied is refused by `vgpu_surface_configure` in words.
WGPUCompositeAlphaMode vgpu_os_clear(void) { return WGPUCompositeAlphaMode_Premultiplied; }

// An ANativeWindow takes one swapchain (VK_ERROR_NATIVE_WINDOW_IN_USE_KHR), whoever's driver it is.
int32_t vgpu_os_one_surface(void) { return 1; }
int32_t vgpu_os_second_surface(const char *driver) {
  (void)driver;
  return 0;
}
int32_t vgpu_os_presentable(void *handle, char *why, size_t size) {
  (void)why; (void)size;
  return ((vui_phone_surface *)handle)->surface != NULL;
}
void vgpu_os_sizing(void *handle, int32_t width, int32_t height) { (void)handle; (void)width; (void)height; }
void vgpu_os_configured(void *handle) { (void)handle; }

int64_t vgpu_os_memory(void *metal) {
  (void)metal;
  return 0;
}
void vgpu_os_nap(void) {
  struct timespec t = {0, 100000};
  nanosleep(&t, NULL);
}
// The system takes no device away; the driver's loss is known by the first call that fails.
void vgpu_os_watch(const char *adapter) { (void)adapter; }
int32_t vgpu_os_removed(char *why, size_t size) {
  (void)why; (void)size;
  return 0;
}

// Tests: the window of an image reader, which nobody sees and nobody reads. It lives as long as the process.
void *vgpu_test_layer(void) {
  AImageReader *reader;
  ANativeWindow *window;
  if (AImageReader_newWithUsage(8, 8, AIMAGE_FORMAT_RGBA_8888, AHARDWAREBUFFER_USAGE_GPU_FRAMEBUFFER, 3, &reader)) return NULL;
  vui_phone_surface *h = calloc(1, sizeof *h);
  if (!h || AImageReader_getWindow(reader, &window)) {
    free(h);
    AImageReader_delete(reader);
    return NULL;
  }
  h->surface = window;
  h->number = 1;
  return h;
}
int32_t vgpu_test_opaque(void *handle) {
  (void)handle;
  return -1;
}
int32_t vgpu_test_gives_up(void *handle) {
  (void)handle;
  return -1;
}
int32_t vgpu_test_remove(void) { return 0; }
