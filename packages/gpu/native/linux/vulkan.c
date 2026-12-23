// The Linux part of the GPU package: surfaces of Wayland's and X11's windows.
#include <dlfcn.h>
#include <stddef.h>
#include <stdlib.h>

#include "../gpu.h"
#include "../os.h"
#include "handle.h"

const char *const vgpu_os_libraries[] = {"$ORIGIN/libwgpu_native.so", "$ORIGIN/../lib/libwgpu_native.so", NULL};

WGPUSurface vgpu_os_surface(const vgpu_functions *w, WGPUInstance instance, void *handle) {
  const linux_handle *h = handle;
  WGPUSurfaceSourceWaylandSurface wayland = {.chain = {.sType = WGPUSType_SurfaceSourceWaylandSurface},
                                             .display = h->display, .surface = h->surface};
  WGPUSurfaceSourceXlibWindow x11 = {.chain = {.sType = WGPUSType_SurfaceSourceXlibWindow},
                                     .display = h->display, .window = h->window};
  if (h->kind != HANDLE_WAYLAND && h->kind != HANDLE_X11) return NULL;
  WGPUSurfaceDescriptor d = {.nextInChain = h->kind == HANDLE_WAYLAND ? &wayland.chain : &x11.chain};
  return w->InstanceCreateSurface(instance, &d);
}

// Nothing to set: wgpu waits a second at most for a frame of a swapchain.
void vgpu_os_configured(void *handle) { (void)handle; }
int32_t vgpu_test_gives_up(void *handle) { return handle != NULL; }

// Vulkan tells what a heap holds (VK_EXT_memory_budget), but wgpu-native gives nobody its device.
int64_t vgpu_os_memory(void *metal) {
  (void)metal;
  return 0;
}

// An X11 window that is never shown. Xlib is asked for at run time: only tests need it here.
void *vgpu_test_layer(void) {
  void *x = dlopen("libX11.so.6", RTLD_NOW | RTLD_LOCAL);
  if (!x) return NULL;
  void *(*open)(const char *);
  unsigned long (*root)(void *);
  unsigned long (*window)(void *, unsigned long, int, int, unsigned, unsigned, unsigned, unsigned long, unsigned long);
  int (*sync)(void *, int);
  *(void **)&open = dlsym(x, "XOpenDisplay");
  *(void **)&root = dlsym(x, "XDefaultRootWindow");
  *(void **)&window = dlsym(x, "XCreateSimpleWindow");
  *(void **)&sync = dlsym(x, "XSync");
  static void *display;
  if (!display) display = open(NULL);
  if (!display) return NULL;
  linux_handle *h = calloc(1, sizeof *h);
  h->kind = HANDLE_X11;
  h->display = display;
  h->window = window(display, root(display), 0, 0, 8, 8, 0, 0, 0);
  sync(display, 0);
  return h;
}
