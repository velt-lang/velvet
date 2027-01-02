// platform (tests): a small app in C in the place where Velt's library comes: it has the functions of
// packages/platform/native/phone/velt.h, and uses vui.h and gpu.h as velvet/platform and velvet/gpu do. So all between Android and the app is what a
// real one has. It draws a colour that goes round with time and a triangle that turns, from a storage buffer. A finger takes the triangle along, and
// the colour with it. A second finger, or the key K, shows the keyboard, or hides it; the key Q ends the app. What is covered is darker at its edge:
// bars, camera, keyboard. While the triangle is away from the middle "back" is the app's, and takes it there. What the app hears goes into the log, but
// never what is typed, nor a link: lengths only.
#include <android/log.h>
#include <math.h>
#include <string.h>

#include "../../../gpu/native/gpu.h"
#include "../../native/phone/velt.h"
#include "../../native/common/heard.h"
#include "../../native/vui.h"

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

static vui_window *window;
static vgpu_surface *surface;
static vgpu_pipeline *triangle, *shade;
static vgpu_buffer *numbers;
static vgpu_bindings *triangle_bound, *shade_bound;
static double width, height, scale, covered[5]; // points
static double x = 0.5, y = 0.5, began, last;
static int started, over, writes, held = -1, working; // working: 1 the card is there, -1 it isn't
static long pictures;
static char typed[256];
static int64_t from, to; // what is chosen in it, in UTF-16 units

static void failed(const char *what) { __android_log_print(ANDROID_LOG_ERROR, "velvet", "%s: %s", what, vgpu_error()); }

static vgpu_pipeline *pipeline(vgpu_shader *s, const char *vertex, const char *fragment) {
  vgpu_pipeline_desc d = {.color_format = vgpu_window_format(), .blend = VGPU_BLEND_PREMULTIPLIED, .samples = 1};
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

static double share(double hue, double at) { // one of red, green, blue of a colour
  double d = fabs(fmod(hue + at, 1) * 6 - 3) - 1;
  return d < 0 ? 0 : d > 1 ? 1 : d;
}
// The app's text as it is now, for the system's input. (The caret is where the triangle is.)
static void tell_text(void) {
  vui_window_set_text_input(window, writes, x * width, y * height, 1, 20, typed, 0, from, to);
}
static int secret;
static void write_or_not(void) {
  writes = !writes;
  tell_text();
}
// The byte at which the unit `at` of UTF-16 begins in UTF-8 text; and how many units there are in so many bytes.
static size_t byte_at(const char *text, int64_t at) {
  const char *c = text;
  while (at > 0 && *c) {
    at -= (*c & 0xF8) == 0xF0 ? 2 : 1;
    do c++; while ((*c & 0xC0) == 0x80);
  }
  return (size_t)(c - text);
}
static int64_t units_in(const char *text) {
  int64_t n = 0;
  for (; *text; text++) n += (*text & 0xC0) == 0x80 ? 0 : (*text & 0xF8) == 0xF0 ? 2 : 1;
  return n;
}
static void replace(int64_t a, int64_t b, const char *text) {
  if (a < 0) a = from, b = to;
  size_t first = byte_at(typed, a), last = byte_at(typed, b), has = strlen(typed), more = strlen(text);
  if (first > last || has - (last - first) + more >= sizeof typed) return;
  memmove(typed + first + more, typed + last, has - last + 1);
  memcpy(typed + first, text, more);
  from = to = a + units_in(text);
}

static void draw(double time) {
  if (!working) working = open_card() ? 1 : -1;
  if (working < 0) return;
  if (!surface && !(surface = vgpu_surface_new(vui_window_surface(window)))) return failed("surface");
  static double had[3];
  const double now[3] = {width, height, scale};
  if (memcmp(had, now, sizeof had)) {
    if (vgpu_surface_configure(surface, (int32_t)lround(width * scale), (int32_t)lround(height * scale), vgpu_window_format(), 1, 2, 0))
      return failed("size");
    memcpy(had, now, sizeof had);
  }
  if (!began) began = time;
  if (held < 0 && !writes) { // (with the keyboard it stays, so that "back" has something to do)
    double part = 1 - exp(-4 * fmin(last ? time - last : 0, 0.1));
    x += part * (0.5 - x);
    y += part * (0.5 - y);
  }
  last = time;
  float all[12] = {(float)(time - began), (float)x, (float)y, 0,
                   (float)(covered[0] * scale), (float)(covered[1] * scale), (float)(fmax(covered[2], covered[4]) * scale),
                   (float)(covered[3] * scale), (float)(width * scale), (float)(height * scale)};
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

static void finger(const vui_event *e) {
  if (e->b != VUI_TOUCH_MOVE) SAY("finger %d: %d at %.1f, %.1f", e->a, e->b, e->x, e->y);
  if (e->b == VUI_TOUCH_BEGIN && held < 0) held = e->a;
  else if (e->b == VUI_TOUCH_BEGIN) write_or_not();
  // (Where something is typed the whole window is the field: a tap on it wants the keyboard, as an app's field does.)
  if (e->b == VUI_TOUCH_END && e->a == held && writes) vui_window_ask_keyboard(window);
  if (e->a != held) return;
  x = e->x / width;
  y = e->y / height;
  if (e->b == VUI_TOUCH_END || e->b == VUI_TOUCH_CANCEL) held = -1;
}
static void key(const vui_event *e) {
  SAY("a key: %d, mods %d", e->b, e->c);
  if (e->b != 1) return;
  if (e->a == 'K') write_or_not();
  if (e->a == 'P') { // the field is a password, or no longer: another field, which begins empty
    secret = !secret;
    typed[0] = 0;
    from = to = 0;
    vui_window_set_text_kind(window, VUI_KIND_TEXT, secret ? VUI_FIELD_SECRET : 0);
    tell_text();
  }
  if (e->a == 'Q') over = 1;
}
// --- What a screen reader hears of it: the app, a text, a button that brings the triangle back to the middle, and a text far below what is
// seen, which has words for its state. By hand, as
// native/common/heard.h has the bytes (an app of Velt's has packages/a11y for it).
// (Not HEARD_…: those are heard.h's.)
enum { NODE_APP = 1, NODE_WORDS, NODE_CENTRE, NODE_FAR };
static _Alignas(8) char told_tree[1024];
static size_t told_length;
static void told(const void *what, size_t length) {
  memcpy(told_tree + told_length, what, length);
  told_length += (length + 7) / 8 * 8;
}
static void told_text(const char *text) {
  uint32_t length = (uint32_t)strlen(text);
  char padded[64] = {0};
  memcpy(padded, &length, 4);
  memcpy(padded + 4, text, length);
  told(padded, 4 + length + 1);
}
// One node with a label, those in it, and the words for its state (NULL: none).
static void told_node(int64_t id, uint32_t role, int32_t can, float y, const char *label, const int64_t *in, uint32_t many, const char *state) {
  size_t start = told_length;
  heard_node n = {.id = id, .role = role, .can = can, .x = 40, .y = y, .width = 240, .height = 60,
                  .parts = HEARD_LABEL | (many ? HEARD_CHILDREN : 0) | (state ? HEARD_STATES_TEXT : 0)};
  told(&n, sizeof n);
  told_text(label);
  if (many) told((uint32_t[]){many, 0}, 8), told(in, 8 * many);
  if (state) told_text(state);
  n.size = (uint32_t)(told_length - start);
  memcpy(told_tree + start, &n, sizeof n);
}
static void tell_tree(void) {
  told_length = sizeof(heard_update);
  memset(told_tree, 0, sizeof told_tree);
  told_node(NODE_APP, HEARD_ROLE_application, 0, 0, "Picture", (int64_t[]){NODE_WORDS, NODE_CENTRE, NODE_FAR}, 3, NULL);
  told_node(NODE_WORDS, HEARD_ROLE_text, 0, 120, "A triangle", NULL, 0, NULL);
  told_node(NODE_CENTRE, HEARD_ROLE_button, HEARD_CAN_PRESS, 200, "Centre", NULL, 0, NULL);
  told_node(NODE_FAR, HEARD_ROLE_text, HEARD_CAN_SHOW, 4000, "Far below", NULL, 0, "out of sight");
  heard_update u = {.version = HEARD_VERSION, .nodes = 4, .number = 1, .root = NODE_APP};
  memcpy(told_tree, &u, sizeof u);
  vui_window_heard(window, told_tree, (int64_t)told_length);
}
static void asked(const vui_event *e) {
  SAY("a reader asks %d of %d", e->a, e->c);
  if (e->a != VUI_ASK_PRESS || e->c != NODE_CENTRE) return;
  x = y = 0.5;
  vui_window_announce(window, "Centred", 0);
}

static void hear(const vui_event *e) {
  switch (e->kind) {
    case VUI_RESIZE:
      width = e->x, height = e->y, scale = e->z;
      SAY("size %.1f x %.1f at %.3f", width, height, scale);
      break;
    case VUI_COVERED:
      covered[0] = e->x, covered[1] = e->y, covered[2] = e->z, covered[3] = e->w, covered[4] = e->at_y;
      SAY("covered %.1f %.1f %.1f %.1f, keyboard %.1f in %.3f s", e->x, e->y, e->z, e->w, e->at_y, e->at_x);
      break;
    case VUI_FRAME: draw(e->x); vui_window_request_frame(window); break;
    case VUI_TOUCH: finger(e); break;
    case VUI_KEY: key(e); break;
    case VUI_COMMIT:
      replace(e->c, e->d, e->text);
      SAY("typed %zu bytes in place of %d to %d: %lld in all", strlen(e->text), e->c, e->d, (long long)units_in(typed));
      tell_text();
      break;
    case VUI_COMPOSE: SAY("composed %zu bytes, %d to %d chosen", strlen(e->text), e->a, e->b); break;
    case VUI_EDIT: SAY("edit %d", e->a); break;
    case VUI_BACK:
      if (e->a != VUI_TOUCH_MOVE) SAY("back %d, %.2f, edge %d", e->a, e->x, e->b);
      if (e->a == VUI_TOUCH_END) x = y = 0.5;
      break;
    case VUI_PAUSED: SAY("paused %d", e->a); last = 0; break;
    case VUI_FOCUS: SAY("focus %d", e->a); break;
    case VUI_MEMORY: SAY("short of memory"); break;
    case VUI_LINK: SAY("a link of %zu bytes", strlen(e->text)); break;
    case VUI_HEARD:
      SAY("heard %d", e->a);
      if (e->a) tell_tree();
      break;
    case VUI_ASK: asked(e); break;
    case VUI_DARK: SAY("dark %d", e->a); break;
    case VUI_TEXT_SCALE: SAY("text %.2f times", e->x); break;
    case VUI_LESS_MOTION: SAY("less motion %d", e->a); break;
    default: break;
  }
}

// --- velt.h: what Velt and velvet/platform have in a library.

void velt_on_fault(void (*told)(const char *message)) { (void)told; }
int32_t velt_start(void (*wake)(void *context), void *context) {
  (void)wake; (void)context;
  if (started) return 1;
  started = 1;
  return 0;
}
int64_t velt_run_ready(void) {
  if (window) return -1;
  SAY("packed as %s, yes to %s", vui_app_variant(), vui_app_allows());
  SAY("begin, settings in a folder: %d, dark %d, less motion %d, text %.2f times", vui_settings_folder() != NULL, vui_dark(), vui_less_motion(),
      vui_text_scale());
  if (vui_begin() || !(window = vui_window_open("Picture", NAN, NAN, 400, 800, 0, 0))) {
    SAY("no window");
    return -1;
  }
  vui_window_set_visible(window, 1);
  vui_window_focus(window);
  vui_window_request_frame(window);
  return -1;
}
int32_t velt_end(void) {
  SAY("end");
  return 0;
}
int32_t velvet_hear(void) {
  if (!window) return 0;
  for (vui_event e = vui_next_event(); e.kind != VUI_NONE; e = vui_next_event()) hear(&e);
  return 1;
}
int32_t velvet_settle(void) {
  vui_window_set_takes_back(window, fabs(x - 0.5) > 0.01 || fabs(y - 0.5) > 0.01);
  return over;
}
