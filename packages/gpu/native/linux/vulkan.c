// The Linux part of the GPU package: surfaces of Wayland's and X11's windows.
#include <dlfcn.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../gpu.h"
#include "../os.h"
#include "handle.h"

static const char *const beside[] = {"$ORIGIN/libwgpu_native.so", "$ORIGIN/../lib/libwgpu_native.so"};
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
  const linux_handle *h = handle;
  WGPUSurfaceSourceWaylandSurface wayland = {.chain = {.sType = WGPUSType_SurfaceSourceWaylandSurface},
                                             .display = h->display, .surface = h->surface};
  WGPUSurfaceSourceXlibWindow x11 = {.chain = {.sType = WGPUSType_SurfaceSourceXlibWindow},
                                     .display = h->display, .window = h->window};
  if (h->kind != HANDLE_WAYLAND && h->kind != HANDLE_X11) return NULL;
  WGPUSurfaceDescriptor d = {.nextInChain = h->kind == HANDLE_WAYLAND ? &wayland.chain : &x11.chain};
  return w->InstanceCreateSurface(instance, &d);
}

// A Wayland surface that is drawn to before it has its place on the screen ends the connection. A ghost never has.
int32_t vgpu_os_visible(void *handle) { return ((linux_handle *)handle)->shown; }

WGPUCompositeAlphaMode vgpu_os_clear(void) { return WGPUCompositeAlphaMode_Premultiplied; }

// NVIDIA's driver refuses a window a second swapchain while the first is there, and wgpu ends the process for that ("Invalid
// surface"), on X11 and on Wayland. Mesa allows it, so no test on Mesa alone sees the difference: tests/linux/lost.c counts
// the surfaces instead.
int32_t vgpu_os_one_surface(void) { return 1; }
// So with Mesa a window outlives also the common loss, that of a submit, when its frame is drawn. Mesa's own driver for
// NVIDIA's cards has another name (NVK). Untried: AMD's own closed driver, which gets a second
// one too. Should it refuse, as NVIDIA's does, its name belongs here.
int32_t vgpu_os_second_surface(const char *driver) { return driver[0] && strcmp(driver, "NVIDIA"); }
int32_t vgpu_os_presentable(void *handle, char *why, size_t size) {
  (void)handle; (void)why; (void)size;
  return 1;
}

// Nothing to set: by its source wgpu waits a second at most for a frame of a swapchain, which nothing here can see.
void vgpu_os_configured(void *handle) { (void)handle; }
int32_t vgpu_test_opaque(void *handle) {
  (void)handle;
  return -1;
}
int32_t vgpu_test_gives_up(void *handle) {
  (void)handle;
  return -1;
}

// Vulkan tells what a heap holds (VK_EXT_memory_budget), but wgpu-native gives nobody its device.
int64_t vgpu_os_memory(void *metal) {
  (void)metal;
  return 0;
}

// X11 windows that are never shown, which live as long as the process. Xlib is asked for at run time: only tests need it here.
typedef struct test_window {
  linux_handle handle;
  struct test_window *before;
} test_window;
static test_window *test_windows;
static int (*resize)(void *, unsigned long, unsigned, unsigned);
static int (*sync)(void *, int);
void *vgpu_test_layer(void) {
  void *x = dlopen("libX11.so.6", RTLD_NOW | RTLD_LOCAL);
  if (!x) return NULL;
  void *(*open)(const char *);
  unsigned long (*root)(void *);
  unsigned long (*window)(void *, unsigned long, int, int, unsigned, unsigned, unsigned, unsigned long, unsigned long);
  *(void **)&open = dlsym(x, "XOpenDisplay");
  *(void **)&root = dlsym(x, "XDefaultRootWindow");
  *(void **)&window = dlsym(x, "XCreateSimpleWindow");
  *(void **)&resize = dlsym(x, "XResizeWindow");
  *(void **)&sync = dlsym(x, "XSync");
  static void *display;
  if (!display) display = open(NULL);
  if (!display) return NULL;
  test_window *t = calloc(1, sizeof *t);
  t->handle = (linux_handle){.kind = HANDLE_X11, .shown = 1, .display = display};
  t->handle.window = window(display, root(display), 0, 0, 8, 8, 0, 0, 0);
  t->before = test_windows;
  test_windows = t;
  sync(display, 0);
  return &t->handle;
}
// NVIDIA's driver has no frame for a surface of another size than its window's; Mesa gives one all the same.
void vgpu_os_sizing(void *handle, int32_t width, int32_t height) {
  for (test_window *t = test_windows; t; t = t->before) {
    if (&t->handle != handle) continue;
    resize(t->handle.display, t->handle.window, (unsigned)width, (unsigned)height);
    sync(t->handle.display, 0);
  }
}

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
