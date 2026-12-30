// gpu (internal): opening a window beside others on X11, NVIDIA's Vulkan driver now and then loses the device, and
// wgpu-native ends the process for it. A program of its own, against wgpu-native alone; no test runs it, as it fails only
// now and then and only there (docs/epics/E14-linux.md).
//
//   many_swapchains <x11|wayland> <alive> <rounds> <frames>
//
// Each round makes a new window and configures a surface for it, 8x8, and draws <frames> frames; the oldest surface goes
// when there are more than <alive>. The windows are never shown. Exit 0: all rounds done. When the device is lost,
// wgpu-native panics in the next wgpuSurfaceConfigure, wgpuSurfaceGetCurrentTexture or wgpuQueueSubmit, and aborts
// (exit 134); the device lost callback is not called.
//
// wgpu-native v29.0.1.1, GTX 1050 Ti Max-Q, driver 580.178.04, Xwayland on a headless sway 1.12; runs that lost it:
//   x11 1 200 0: 0 of 10      x11 2 2 2: 3 of 150       x11 3 3 2: 8 of 100
//   x11 2 200 0: 0 of 10      x11 2 200 2: 1 of 10      x11 8 200 0: 3 of 10
//   x11 60 200 0: 8 of 10     x11 60 200 2: 9 of 10
//   wayland, the same numbers alive (1, 2, 8, 60): 0 of 60. Intel UHD 630 (Mesa), x11 and wayland: 0 of 30 each.
//
// From packages/gpu, after `velt native build`, with lib=$PWD/target/velt-native/x86_64-unknown-linux-gnu/shared:
//   cc tests/linux/many_swapchains.c -o many_swapchains -Inative/include -L$lib -lvelt_c_velvet_gpu__wgpu -Wl,-rpath,$lib -lX11
//      -lwayland-client
#include <X11/Xlib.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wayland-client.h>

#include "webgpu/webgpu.h"
#include "webgpu/wgpu.h"

enum { MOST = 1000 };
static WGPUInstance instance;
static WGPUAdapter adapter;
static WGPUDevice device;
static WGPUQueue queue;
static Display *x11;
static struct wl_display *wayland;
static struct wl_compositor *compositor;
static volatile int rounds_done;

static void say(WGPUStringView s) {
  if (s.data) fprintf(stderr, "%.*s\n", (int)(s.length == WGPU_STRLEN ? strlen(s.data) : s.length), s.data);
}
static void on_adapter(WGPURequestAdapterStatus status, WGPUAdapter got, WGPUStringView why, void *a, void *b) {
  (void)a; (void)b;
  if (status == WGPURequestAdapterStatus_Success) adapter = got;
  else say(why);
}
static void on_device(WGPURequestDeviceStatus status, WGPUDevice got, WGPUStringView why, void *a, void *b) {
  (void)a; (void)b;
  if (status == WGPURequestDeviceStatus_Success) device = got;
  else say(why);
}
static void on_lost(WGPUDevice const *d, WGPUDeviceLostReason reason, WGPUStringView why, void *a, void *b) {
  (void)d; (void)a; (void)b;
  fprintf(stderr, "device lost callback, reason %d: ", (int)reason);
  say(why);
}
static void on_error(WGPUDevice const *d, WGPUErrorType type, WGPUStringView why, void *a, void *b) {
  (void)d; (void)a; (void)b;
  fprintf(stderr, "error %d: ", (int)type);
  say(why);
}
static void on_abort(int signal_number) {
  (void)signal_number;
  char text[64];
  int n = snprintf(text, sizeof text, "aborted after %d rounds\n", rounds_done);
  if (write(2, text, (size_t)n) < 0) _exit(1);
  _exit(134);
}

static void on_global(void *data, struct wl_registry *r, uint32_t name, const char *interface, uint32_t version) {
  (void)data; (void)version;
  if (!strcmp(interface, wl_compositor_interface.name)) compositor = wl_registry_bind(r, name, &wl_compositor_interface, 4);
}
static void on_gone(void *data, struct wl_registry *r, uint32_t name) { (void)data; (void)r; (void)name; }

static WGPUSurface surface_new(void) {
  WGPUSurfaceSourceXlibWindow x = {.chain = {.sType = WGPUSType_SurfaceSourceXlibWindow}, .display = x11};
  WGPUSurfaceSourceWaylandSurface w = {.chain = {.sType = WGPUSType_SurfaceSourceWaylandSurface}, .display = wayland};
  if (x11) {
    x.window = XCreateSimpleWindow(x11, DefaultRootWindow(x11), 0, 0, 8, 8, 0, 0, 0);
    XSync(x11, False);
  } else {
    w.surface = wl_compositor_create_surface(compositor);
  }
  WGPUSurfaceDescriptor d = {.nextInChain = x11 ? &x.chain : &w.chain};
  return wgpuInstanceCreateSurface(instance, &d);
}

static int frame(WGPUSurface s) {
  WGPUSurfaceTexture t = {0};
  wgpuSurfaceGetCurrentTexture(s, &t);
  if (!t.texture) return fprintf(stderr, "no frame, status %d\n", (int)t.status), 1;
  WGPUTextureView view = wgpuTextureCreateView(t.texture, NULL);
  WGPURenderPassColorAttachment color = {.view = view, .depthSlice = WGPU_DEPTH_SLICE_UNDEFINED,
                                         .loadOp = WGPULoadOp_Clear, .storeOp = WGPUStoreOp_Store};
  WGPURenderPassDescriptor pd = {.colorAttachmentCount = 1, .colorAttachments = &color};
  WGPUCommandEncoder encoder = wgpuDeviceCreateCommandEncoder(device, NULL);
  WGPURenderPassEncoder pass = wgpuCommandEncoderBeginRenderPass(encoder, &pd);
  wgpuRenderPassEncoderEnd(pass);
  WGPUCommandBuffer commands = wgpuCommandEncoderFinish(encoder, NULL);
  wgpuQueueSubmit(queue, 1, &commands);
  wgpuSurfacePresent(s);
  wgpuCommandBufferRelease(commands);
  wgpuRenderPassEncoderRelease(pass);
  wgpuCommandEncoderRelease(encoder);
  wgpuTextureViewRelease(view);
  wgpuTextureRelease(t.texture);
  return 0;
}

int main(int count, char **arguments) {
  if (count != 5) return fprintf(stderr, "many_swapchains <x11|wayland> <alive> <rounds> <frames>\n"), 2;
  int alive = atoi(arguments[2]), rounds = atoi(arguments[3]), frames = atoi(arguments[4]);
  if (alive < 1 || alive > MOST) return fprintf(stderr, "alive: 1 to %d\n", MOST), 2;
  signal(SIGABRT, on_abort);
  if (!strcmp(arguments[1], "x11")) {
    x11 = XOpenDisplay(NULL);
    if (!x11) return fprintf(stderr, "no X11 display\n"), 2;
  } else {
    wayland = wl_display_connect(NULL);
    if (!wayland) return fprintf(stderr, "no Wayland display\n"), 2;
    static const struct wl_registry_listener listener = {on_global, on_gone};
    wl_registry_add_listener(wl_display_get_registry(wayland), &listener, NULL);
    wl_display_roundtrip(wayland);
    if (!compositor) return fprintf(stderr, "no wl_compositor\n"), 2;
  }

  WGPUInstanceExtras extras = {.chain = {.sType = (WGPUSType)WGPUSType_InstanceExtras},
                               .backends = WGPUInstanceBackend_Vulkan};
  WGPUInstanceDescriptor id = {.nextInChain = &extras.chain};
  instance = wgpuCreateInstance(&id);
  wgpuInstanceRequestAdapter(instance, NULL,
                             (WGPURequestAdapterCallbackInfo){.mode = WGPUCallbackMode_AllowSpontaneous,
                                                              .callback = on_adapter});
  if (!adapter) return 2;
  WGPUAdapterInfo info = {0};
  if (wgpuAdapterGetInfo(adapter, &info) == WGPUStatus_Success) say(info.device);
  WGPUDeviceDescriptor dd = {
      .deviceLostCallbackInfo = {.mode = WGPUCallbackMode_AllowSpontaneous, .callback = on_lost},
      .uncapturedErrorCallbackInfo = {.callback = on_error}};
  wgpuAdapterRequestDevice(adapter, &dd,
                           (WGPURequestDeviceCallbackInfo){.mode = WGPUCallbackMode_AllowSpontaneous,
                                                           .callback = on_device});
  if (!device) return 2;
  queue = wgpuDeviceGetQueue(device);

  static WGPUSurface all[MOST];
  for (int i = 0; i < rounds; i++) {
    WGPUSurface *place = &all[i % alive];
    if (*place) wgpuSurfaceRelease(*place);
    *place = surface_new();
    if (!*place) return 2;
    WGPUSurfaceConfiguration c = {.device = device, .format = WGPUTextureFormat_BGRA8Unorm,
                                  .usage = WGPUTextureUsage_RenderAttachment, .width = 8, .height = 8,
                                  .alphaMode = WGPUCompositeAlphaMode_Auto, .presentMode = WGPUPresentMode_Immediate};
    wgpuSurfaceConfigure(*place, &c);
    for (int f = 0; f < frames; f++) if (frame(*place)) return 2;
    if (wayland) wl_display_roundtrip(wayland);
    rounds_done = i + 1;
  }
  fprintf(stderr, "all %d rounds done\n", rounds);
  _exit(0); // what is left goes with the process
}
