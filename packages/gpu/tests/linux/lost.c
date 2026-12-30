// gpu (internal): a device that the system takes away while a window's frame is held, which no test in Velt can bring
// about: there frames are given back first. linux.test.velt builds and runs it for each moment: without a GPU, and with
// one ("gpu") where there is an X server. Prints what doesn't hold, and gives 1.
#include <dlfcn.h>

#include "../../native/linux/handle.h"
#include "../../native/wgpu.c"

enum { NONE, OUT, DRAWN, SHOWN, MOMENTS };

static int wrong;
#define HOLDS(what) do { if (!(what)) wrong = 1, printf("%d: %s\n", __LINE__, #what); } while (0)

// The surfaces of the one window: how many there are, and whether one was made while another was there.
static WGPUSurface (*make)(WGPUInstance, const WGPUSurfaceDescriptor *);
static void (*release)(WGPUSurface);
static int there, two;
static WGPUSurface counted(WGPUInstance i, const WGPUSurfaceDescriptor *d) {
  if (there++) two = 1;
  return make(i, d);
}
static void uncounted(WGPUSurface s) {
  there--;
  release(s);
}

static int configure(vgpu_surface *s) { return vgpu_surface_configure(s, 24, 16, VGPU_FORMAT_BGRA8, 1, 2, 0); }

// Whether a test's window has the size its surface has: NVIDIA's driver gives no frame otherwise, Mesa does.
static int sized(const linux_handle *h) {
  void *x = dlopen("libX11.so.6", RTLD_NOW | RTLD_LOCAL);
  int (*ask)(void *, unsigned long, unsigned long *, int *, int *, unsigned *, unsigned *, unsigned *, unsigned *);
  *(void **)&ask = dlsym(x, "XGetGeometry");
  unsigned long root;
  int left, top;
  unsigned width = 0, height = 0, border, depth;
  ask(h->display, h->window, &root, &left, &top, &width, &height, &border, &depth);
  return width == 24 && height == 16;
}

int main(int count, char **words) {
  int moment = count > 1 ? atoi(words[1]) : NONE, gpu = count > 2 && !strcmp(words[2], "gpu");
  void *window = gpu ? vgpu_test_layer() : &moment;
  if (!window) return printf("no window\n");
  const char *named = getenv("VELVET_WGPU_LIB");
  if (gpu ? vgpu_open(named ? named : "") : vgpu_open_none()) return printf("%s\n", vgpu_error());
  make = w.InstanceCreateSurface;
  release = w.SurfaceRelease;
  w.InstanceCreateSurface = counted;
  w.SurfaceRelease = uncounted;

  vgpu_surface *s = vgpu_surface_new(window);
  HOLDS(s && !configure(s));
  HOLDS(!gpu || sized(window));
  vgpu_texture *t = moment > NONE ? vgpu_surface_acquire(s) : NULL;
  HOLDS(!t == (moment == NONE));
  if (moment >= DRAWN) {
    vgpu_pass_desc into = {.color = t, .clear = 1, .a = 1};
    vgpu_pass_begin(&into);
    vgpu_pass_end();
    HOLDS(!vgpu_submit());
  }
  if (moment == SHOWN) vgpu_surface_present(s);

  // As when the system does it: known by the first call that fails, so nothing was given back before.
  w.DeviceDestroy(device);
  lose("the system took it");
  HOLDS(vgpu_lost());
  HOLDS(!vgpu_reopen());
  // A frame that can't be given back holds the window. With NVIDIA's driver it gets no other surface then, and says so;
  // nor with one that has no name. With Mesa's it goes on.
  int kept = moment == OUT || moment == DRAWN, goes_on = !kept;
  char real[sizeof driver_name];
  memcpy(real, driver_name, sizeof real);
  HOLDS(!gpu || real[0]);
  if (kept) {
    static const char *const refused[] = {"NVIDIA", ""};
    for (int i = 0; i < 2; i++) {
      strcpy(driver_name, refused[i]);
      HOLDS(configure(s) && strstr(vgpu_error(), "open another"));
    }
    HOLDS(!two);
    strcpy(driver_name, gpu ? real : "llvmpipe");
    goes_on = strcmp(driver_name, "NVIDIA") != 0;
  }
  if (goes_on) {
    HOLDS(!configure(s));
    // More than once round its images.
    for (int i = 0; i < 6; i++) {
      HOLDS(vgpu_surface_acquire(s));
      vgpu_surface_present(s);
    }
    HOLDS(!vgpu_lost());
  }
  HOLDS(two == (kept && goes_on));
  vgpu_surface_free(s);
  HOLDS(there == kept);
  fflush(stdout);
  return wrong;
}
