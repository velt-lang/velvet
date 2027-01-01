// gpu (internal): a phone's window, whose surface goes and comes back while its handle stays. No desktop has one, so this plays it
// with layers of no window; phone.test.velt builds and runs it, without a GPU and with one ("gpu"). Prints what doesn't hold, and gives 1.
#include "../native/phone/handle.c"
#include "../native/wgpu.c"

static int wrong;
#define HOLDS(what) do { if (!(what)) wrong = 1, printf("%d: %s\n", __LINE__, #what); } while (0)

static vgpu_phone phone;
// The surfaces there are, and how many were made.
static WGPUSurface (*make)(WGPUInstance, const WGPUSurfaceDescriptor *);
static void (*release)(WGPUSurface);
static int there, made;
static WGPUSurface counted(WGPUInstance i, const WGPUSurfaceDescriptor *d) {
  there++, made++;
  return make(i, d);
}
static void uncounted(WGPUSurface s) {
  there--;
  release(s);
}

static void comes(void *layer) {
  phone.surface = layer;
  phone.number++;
}
static void goes(void) {
  phone.going(phone.of);
  phone.surface = NULL;
}
static int configure(vgpu_surface *s, int32_t width) { return vgpu_surface_configure(s, width, 16, VGPU_FORMAT_BGRA8, 1, 2, 0); }
static void draw(vgpu_texture *t) {
  vgpu_pass_desc into = {.color = t, .clear = 1, .a = 1};
  vgpu_pass_begin(&into);
}
static int picture(vgpu_surface *s) {
  vgpu_texture *t = vgpu_surface_acquire(s);
  if (!t) return 0;
  draw(t);
  vgpu_pass_end();
  int bad = vgpu_submit();
  vgpu_surface_present(s);
  return !bad;
}

int main(int count, char **words) {
  int gpu = count > 1 && !strcmp(words[1], "gpu");
  void *layers[] = {gpu ? vgpu_test_layer() : &there, gpu ? vgpu_test_layer() : &made};
  if (!layers[0] || !layers[1]) return printf("no layer\n");
  const char *named = getenv("VELVET_WGPU_LIB");
  if (gpu ? vgpu_open(named ? named : "") : vgpu_open_none()) return printf("%s\n", vgpu_error());
  make = w.InstanceCreateSurface;
  release = w.SurfaceRelease;
  w.InstanceCreateSurface = counted;
  w.SurfaceRelease = uncounted;

  // The app begins before there is one: it can be sized, has no frame, and that is no error.
  int64_t errors = vgpu_error_count();
  vgpu_surface *s = vgpu_surface_new(&phone);
  HOLDS(s && phone.going && !there);
  HOLDS(!configure(s, 24) && !vgpu_surface_acquire(s) && !there);
  comes(layers[0]);
  HOLDS(picture(s) && there == 1);
  HOLDS(picture(s) && made == 1);

  // It goes between two pictures, and then in the middle of one, whose commands were not sent yet.
  goes();
  HOLDS(!there && !vgpu_surface_acquire(s));
  comes(layers[1]);
  HOLDS(picture(s) && there == 1 && made == 2);
  vgpu_texture *t = vgpu_surface_acquire(s);
  draw(t);
  int64_t sent = vgpu_submits();
  goes();
  HOLDS(!there && vgpu_submits() > sent && !t->texture);
  HOLDS(!vgpu_surface_acquire(s));

  // Another size comes while there is none: the next picture has it.
  HOLDS(!configure(s, 40));
  comes(layers[0]);
  t = vgpu_surface_acquire(s);
  HOLDS(t && t->width == 40);
  vgpu_surface_present(s);
  HOLDS(there == 1 && made == 3);

  // The app goes behind and comes back with the surface it had, as on iOS: let go of all the same.
  phone.going(phone.of);
  HOLDS(!there);
  HOLDS(picture(s) && there == 1 && made == 4);

  // Another comes without a word about the old one. And the device is lost while there is none.
  comes(layers[1]);
  HOLDS(picture(s) && there == 1 && made == 5);
  goes();
  vgpu_lose();
  HOLDS(!vgpu_reopen() && !configure(s, 24) && !there);
  comes(layers[0]);
  HOLDS(picture(s) && there == 1 && made == 6);

  // A program makes another surface for the window, and lets the old one go only then: it is the new one that hears of it.
  vgpu_surface *old = s;
  s = vgpu_surface_new(&phone);
  HOLDS(s && !there && !configure(s, 24));
  HOLDS(picture(s) && there == 1);
  vgpu_surface_free(old);
  HOLDS(phone.going && there == 1);
  goes();
  HOLDS(!there);
  comes(layers[1]);
  HOLDS(picture(s) && there == 1);
  HOLDS(vgpu_error_count() == errors);

  vgpu_surface_free(s);
  HOLDS(!there && !phone.going);
  return wrong;
}
