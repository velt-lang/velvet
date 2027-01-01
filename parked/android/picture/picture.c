// parked/android (not part of the product): a small app behind host.h, drawn by our own packages/gpu/native as it is: a colour that goes round
// with time and a triangle that turns, from a storage buffer. A finger takes the triangle along, and the colour with it. A second finger,
// or the key K, shows the keyboard, or hides it; the key Q ends the app. What is covered is drawn darker at its edge: bars, camera, keyboard. While the triangle is away from the
// middle "back" is the app's, and takes it there. All else that the host says goes into the log, but never what is typed: lengths only.
#include <android/log.h>
#include <math.h>
#include <string.h>
#include <time.h>

#include "../../../packages/gpu/native/gpu.h"
#include "../host/host.h"
#include "../../../packages/platform/native/vui.h"

#define SAY(...) __android_log_print(ANDROID_LOG_INFO, "velvet", __VA_ARGS__)

static const char shader[] =
    "struct All { turn: vec4f, covered: vec4f, size: vec4f }\n"
    "@group(0) @binding(0) var<storage, read> all: All;\n"
    "@vertex fn corner(@builtin(vertex_index) i: u32) -> @builtin(position) vec4f {\n"
    "  let a = all.turn.x + f32(i) * 2.0943951;\n"
    "  let r = 0.35 * min(all.size.x, all.size.y);\n"
    "  let at = vec2f(all.turn.y, all.turn.z) * all.size.xy + r * vec2f(cos(a), sin(a));\n"
    "  return vec4f(2.0 * at.x / all.size.x - 1.0, 1.0 - 2.0 * at.y / all.size.y, 0.0, 1.0);\n"
    "}\n"
    "@fragment fn colour() -> @location(0) vec4f { return vec4f(1.0); }\n"
    "@vertex fn whole(@builtin(vertex_index) i: u32) -> @builtin(position) vec4f {\n"
    "  return vec4f(f32(i & 1u) * 4.0 - 1.0, f32(i >> 1u) * 4.0 - 1.0, 0.0, 1.0);\n"
    "}\n"
    "@fragment fn edge(@builtin(position) p: vec4f) -> @location(0) vec4f {\n"
    "  let c = all.covered;\n"
    "  let free = p.y >= c.x && p.x < all.size.x - c.y && p.y < all.size.y - c.z && p.x >= c.w;\n"
    "  return vec4f(0.0, 0.0, 0.0, select(0.35, 0.0, free));\n"
    "}\n";

static vui_phone_surface handle;
static vgpu_surface *surface;
static vgpu_pipeline *triangle, *shade;
static vgpu_buffer *numbers;
static vgpu_bindings *triangle_bound, *shade_bound;
static double width, height, scale, edges[4], keyboard; // points
static double x = 0.5, y = 0.5, began, last;
static int front, wants, working;
static int64_t held = -1;
static long pictures;
static char typed[256];

static vui_next next(void) { // an animation: a picture at each refresh, as long as somebody sees it
  int back = fabs(x - 0.5) > 0.01 || fabs(y - 0.5) > 0.01;
  return (vui_next){-1, wants | (front && handle.surface ? VUI_WANTS_PICTURE : 0) | (back ? VUI_WANTS_BACK : 0)};
}
static void failed(const char *what) { __android_log_print(ANDROID_LOG_ERROR, "velvet", "%s: %s", what, vgpu_error()); }

static vgpu_pipeline *pipeline(vgpu_shader *s, const char *vertex, const char *fragment) {
  vgpu_pipeline_desc d = {.color_format = VGPU_FORMAT_RGBA8, .blend = VGPU_BLEND_PREMULTIPLIED, .samples = 1};
  vgpu_pipeline *p = vgpu_pipeline_new(s, vertex, fragment, &d);
  if (!p) failed(vertex);
  return p;
}
static vgpu_bindings *bound(vgpu_pipeline *p) {
  vgpu_binding b = {.slot = 0, .kind = VGPU_BIND_BUFFER, .resource = numbers};
  return vgpu_bindings_new(p, 0, &b, 1);
}
static int open_card(void) {
#ifdef NO_CARD
  if (vgpu_open_none()) return failed("open"), 0;
#else
  if (vgpu_open("")) return failed("open"), 0;
#endif
  SAY("%s, %d storage buffers a shader, %d textures", vgpu_adapter_name(), vgpu_most_buffers(), vgpu_most_textures());
  vgpu_shader *s = vgpu_shader_new(shader, strlen(shader));
  if (!s) return failed("shader"), 0;
  if (!(numbers = vgpu_buffer_new(48, VGPU_BUFFER_STORAGE))) return failed("buffer"), 0;
  if (!(triangle = pipeline(s, "corner", "colour")) || !(shade = pipeline(s, "whole", "edge"))) return 0;
  if (!(triangle_bound = bound(triangle)) || !(shade_bound = bound(shade))) return failed("bindings"), 0;
  return 1;
}

// The gpu package will do this by itself, behind a handle that stays.
static void going(void *of) {
  (void)of;
  vgpu_wait();
  vgpu_surface_free(surface);
  surface = NULL;
}

static double share(double hue, double at) { // one of red, green, blue of a colour
  double d = fabs(fmod(hue + at, 1) * 6 - 3) - 1;
  return d < 0 ? 0 : d > 1 ? 1 : d;
}
static void draw(double time) {
  if (!working || !surface) return;
  if (!began) began = time;
  if (held < 0) {
    double part = 1 - exp(-4 * (last ? time - last : 0));
    if (!(wants & VUI_WANTS_KEYBOARD)) part = 0; // (so that "back" has something to do)
    x += part * (0.5 - x);
    y += part * (0.5 - y);
  }
  last = time;
  float all[12] = {(float)(time - began), (float)x, (float)y, 0,
                   (float)(edges[0] * scale), (float)(edges[1] * scale), (float)(fmax(edges[2], keyboard) * scale),
                   (float)(edges[3] * scale), (float)(width * scale), (float)(height * scale)};
  vgpu_buffer_write(numbers, 0, all, sizeof all);
  vgpu_texture *frame = vgpu_surface_acquire(surface);
  if (!frame) return;
  double hue = held >= 0 ? x : fmod((time - began) / 12, 1), bright = 0.75;
  vgpu_pass_desc pass = {.color = frame, .clear = 1, .r = bright * share(hue, 0), .g = bright * share(hue, 2.0 / 3),
                         .b = bright * share(hue, 1.0 / 3), .a = 1};
  vgpu_pass_begin(&pass);
  vgpu_pass_pipeline(triangle);
  vgpu_pass_bind(0, triangle_bound);
  vgpu_pass_draw(3, 1, 0, 0);
  vgpu_pass_pipeline(shade);
  vgpu_pass_bind(0, shade_bound);
  vgpu_pass_draw(3, 1, 0, 0);
  vgpu_pass_end();
  if (vgpu_submit() && pictures < 3) failed("submit");
  vgpu_surface_present(surface);
  if (++pictures == 1 || pictures % 300 == 0) SAY("%ld pictures, %lld faults", pictures, (long long)vgpu_error_count());
}
static double now(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

vui_next vui_host_begin(void (*wake)(void *), void *context) {
  (void)wake; (void)context;
  SAY("begin");
#ifdef IN_APP
  void try_fonts(void);
  try_fonts();
#endif
  return next();
}
void vui_host_end(void) { SAY("end"); }
vui_next vui_host_turn(void) { return next(); }
vui_next vui_host_surface(int32_t window, void *native, double w, double h, double s, const double e[4]) {
  (void)window;
  if (native != handle.surface) {
    if (handle.going) handle.going(handle.of);
    handle = (vui_phone_surface){.surface = native, .number = handle.number + 1};
  }
  SAY("surface %d: %s %.1f x %.1f at %.3f, covered %.1f %.1f %.1f %.1f", handle.number, native ? "there," : "gone", w, h, s, e[0],
      e[1], e[2], e[3]);
  if (!native) return next();
  width = w, height = h, scale = s;
  memcpy(edges, e, sizeof edges);
  if (!working && !(working = open_card())) return next();
  if (!surface) {
    if (!(surface = vgpu_surface_new(&handle))) return failed("surface"), next();
    handle.going = going;
  }
  if (vgpu_surface_configure(surface, (int32_t)lround(w * s), (int32_t)lround(h * s), VGPU_FORMAT_RGBA8, 1, 2, 0)) failed("size");
  draw(now());
  return next();
}
vui_next vui_host_picture(int32_t window, double time, double interval) {
  (void)window; (void)interval;
  draw(time);
  return next();
}
vui_next vui_host_fingers(int32_t window, const vui_finger *all, int32_t count, int32_t mods) {
  (void)window; (void)mods;
  for (int i = 0; i < count; i++) {
    vui_finger f = all[i];
    if (f.what != VUI_TOUCH_MOVE) SAY("finger %lld: %d at %.1f, %.1f", (long long)f.id, f.what, f.x, f.y);
    if (f.what == VUI_TOUCH_BEGIN && held < 0) held = f.id;
    else if (f.what == VUI_TOUCH_BEGIN) wants ^= VUI_WANTS_KEYBOARD;
    if (f.id != held) continue;
    x = f.x / width;
    y = f.y / height;
    if (f.what == VUI_TOUCH_END || f.what == VUI_TOUCH_CANCEL) held = -1;
  }
  return next();
}
vui_next vui_host_key(int32_t window, int32_t key, int32_t action, int32_t mods, int32_t code, const char *text) {
  (void)window;
  (void)code;
  if (key == 'K' && action == 1) wants ^= VUI_WANTS_KEYBOARD;
  if (key == 'Q' && action == 1) wants |= VUI_WANTS_END;
  SAY("a key: %d, mods %d, types %zu bytes", action, mods, text ? strlen(text) : 0);
  return next();
}
vui_next vui_host_text(int32_t window, int32_t what, const char *text, const vui_places *at) {
  (void)window;
  size_t has = strlen(typed);
  // Only ASCII is counted right here; a real app has its own text.
  if (what == VUI_TEXT_INSERT && at->replace_from >= 0 && (size_t)at->replace_to <= has)
    memmove(typed + at->replace_from, typed + at->replace_to, has - (size_t)at->replace_to + 1);
  else if (what == VUI_TEXT_INSERT && has + strlen(text) < sizeof typed) strcat(typed, text);
  SAY("text %d: %zu bytes, selected %d to %d, in place of %d to %d; %zu in all", what, strlen(text), (int)at->from, (int)at->to,
      (int)at->replace_from, (int)at->replace_to, strlen(typed));
  return next();
}
vui_next vui_host_edit(int32_t window, int32_t edit) {
  (void)window;
  SAY("edit %d", edit);
  return next();
}
vui_next vui_host_keyboard(int32_t window, double h, double seconds) {
  (void)window;
  SAY("keyboard %.1f high in %.3f s", h, seconds);
  keyboard = h;
  return next();
}
vui_next vui_host_front(int32_t window, int32_t how) {
  (void)window;
  SAY("front %d", how);
  front = how;
  last = 0;
  if (!how && working) vgpu_wait();
  return next();
}
vui_next vui_host_back(int32_t window, int32_t what, double how_far, int32_t edge) {
  (void)window;
  if (what != VUI_TOUCH_MOVE) SAY("back %d, %.2f, edge %d", what, how_far, edge);
  if (what == VUI_TOUCH_END) x = y = 0.5;
  return next();
}
vui_next vui_host_link(int32_t window, const char *url) {
  (void)window;
  SAY("a link of %zu bytes", strlen(url)); // never the address itself
  return next();
}
vui_next vui_host_memory(void) {
  SAY("short of memory");
  return next();
}
vui_next vui_host_wishes(void) {
  SAY("wishes");
  return next();
}
