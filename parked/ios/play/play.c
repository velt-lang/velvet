// parked/ios/play: what stands behind the host until Velt has a program for the iPhone: it hears all that the view tells, and shows it in plain
// rectangles through packages/gpu/native. Covered edges are dark red, the keyboard's top is a white line, each finger a square, the grey box a field
// with a block for each unit of its text and a yellow caret. A tap on the box gives it the focus, elsewhere takes it.
// It writes what it hears, a line each, to stderr and to the file PLAY_SAYS, which tour.m and the script read.
#include "play.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../../packages/gpu/native/gpu.h"
#include "../../../packages/platform/native/vui.h"
#include "../host/copy.h"

play_state play;
static copy text = {.composed = {-1, -1}};
static char *shown; // its text as UTF-8, for the field's struct
static vui_host_field field;
static int changed, told_text, calling;
static FILE *says;

static vui_phone_surface window_is; // as the platform package has it: the handle that stays
static vgpu_surface *surface;
static vgpu_pipeline *pipeline;
static vgpu_buffer *numbers;
static vgpu_bindings *bound;

typedef struct {
  float x, y, w, h, r, g, b, a;
} rect;
enum { RECTS = 512, FINGERS = 10 };
static struct {
  int64_t id;
  double x, y;
} fingers[FINGERS];

static const char shader[] =
    "struct Rect { at: vec4f, colour: vec4f }\n"
    "@group(0) @binding(0) var<storage, read> rects: array<Rect>;\n"
    "struct Out { @builtin(position) at: vec4f, @location(0) colour: vec4f }\n"
    "@vertex fn corner(@builtin(vertex_index) i: u32, @builtin(instance_index) n: u32) -> Out {\n"
    "  let r = rects[n + 1u]; let all = rects[0].at.zw;\n"
    "  let p = r.at.xy + r.at.zw * vec2f(f32(i & 1u), f32(i >> 1u));\n"
    "  return Out(vec4f(2.0 * p.x / all.x - 1.0, 1.0 - 2.0 * p.y / all.y, 0.0, 1.0), r.colour);\n"
    "}\n"
    "@fragment fn colour(o: Out) -> @location(0) vec4f { return o.colour; }\n";

static void say(const char *form, ...) {
  va_list all;
  char line[600];
  va_start(all, form);
  vsnprintf(line, sizeof line, form, all);
  va_end(all);
  fprintf(stderr, "play: %.3f %s\n", vui_now(), line);
  if (!says && getenv("PLAY_SAYS")) says = fopen(getenv("PLAY_SAYS"), "w");
  if (says) fprintf(says, "%.3f %s\n", vui_now(), line), fflush(says);
}
void play_say(const char *line) { say("%s", line); }

void host_fault(const char *line);
static void must(const void *made, const char *what) {
  if (made) return;
  host_fault(vgpu_error());
  say("FAILED %s: %s", what, vgpu_error());
  abort();
}

static void texted(void) {
  free(shown);
  shown = copy_text(&text, (span){0, copy_end(&text)});
  changed = told_text = 1;
}

static void enter(void) { play.nested += calling++ > 0; }
// After every call: as the real one, the turn of what is ready; here nothing ever is. A call in a call only queues.
static vui_next next(void) {
  vui_next n = {.due = -1};
  calling--;
  if (changed || play.moving) n.wants |= VUI_WANTS_PICTURE;
  if (play.focused) n.wants |= VUI_WANTS_KEYBOARD;
  if (told_text) n.wants |= VUI_WANTS_TEXT;
  told_text = 0;
  return n;
}

static rect of(double x, double y, double w, double h, uint32_t rgb) {
  return (rect){(float)x, (float)y, (float)w, (float)h, (float)(rgb >> 16) / 255, (float)(rgb >> 8 & 255) / 255, (float)(rgb & 255) / 255, 1};
}

static void box(double at[4]) {
  double bottom = fmax(play.edges[2], play.keyboard);
  at[0] = play.edges[3] + 16, at[2] = play.width - play.edges[3] - play.edges[1] - 32;
  at[3] = 44, at[1] = play.height - bottom - 16 - at[3];
}

static void draw(void) {
  if (!surface || play.front == VUI_HOST_BEHIND) return;
  vgpu_texture *frame = vgpu_surface_acquire(surface);
  if (!frame) {
    say("no frame");
    return;
  }
  rect all[RECTS];
  int n = 0;
  all[n++] = of(0, 0, play.width, play.height, 0);
  const double *e = play.edges;
  all[n++] = of(0, 0, play.width, e[0], 0x602020);
  all[n++] = of(0, play.height - e[2], play.width, e[2], 0x602020);
  all[n++] = of(0, 0, e[3], play.height, 0x602020);
  all[n++] = of(play.width - e[1], 0, e[1], play.height, 0x602020);
  if (play.keyboard > 0) all[n++] = of(0, play.height - play.keyboard - 2, play.width, 2, 0xFFFFFF);
  double b[4];
  box(b);
  all[n++] = of(b[0], b[1], b[2], b[3], play.focused ? 0x707880 : 0x404850);
  for (int64_t i = 0; i < text.count && i < 200; i++) {
    int composed = i >= text.composed.from && i < text.composed.to;
    all[n++] = of(b[0] + 8 + 10 * (double)i, b[1] + 10, 8, 24, composed ? 0x80C0FF : 0xE0E0E0);
  }
  if (play.focused) all[n++] = of(b[0] + 7 + 10 * (double)text.selected.to, b[1] + 6, 2, 32, 0xFFE000);
  for (int i = 0; i < FINGERS; i++) {
    if (fingers[i].id) all[n++] = of(fingers[i].x - 22, fingers[i].y - 22, 44, 44, 0x40FF80);
  }
  vgpu_buffer_write(numbers, 0, all, (uint64_t)n * sizeof *all);
  vgpu_pass_desc pass = {.color = frame, .clear = 1, .r = 0.1, .g = 0.12, .b = 0.2 + 0.1 * play.linked, .a = 1};
  vgpu_pass_begin(&pass);
  vgpu_pass_pipeline(pipeline);
  vgpu_pass_bind(0, bound);
  vgpu_pass_draw(4, n - 1, 0, 0);
  vgpu_pass_end();
  if (vgpu_submit()) say("FAILED submit: %s", vgpu_error());
  vgpu_surface_present(surface);
  play.pictures++;
  changed = 0;
}

static void graphics(void) {
  if (vgpu_open("")) must(NULL, "the graphics library");
  must(surface = vgpu_surface_new(&window_is), "surface");
  vgpu_shader *s = vgpu_shader_new(shader, strlen(shader));
  must(s, "shader");
  vgpu_pipeline_desc d = {.color_format = VGPU_FORMAT_BGRA8, .samples = 1, .strip = 1};
  must(pipeline = vgpu_pipeline_new(s, "corner", "colour", &d), "pipeline");
  must(numbers = vgpu_buffer_new(RECTS * sizeof(rect), VGPU_BUFFER_STORAGE), "buffer");
  vgpu_binding one = {.slot = 0, .kind = VGPU_BIND_BUFFER, .resource = numbers};
  must(bound = vgpu_bindings_new(pipeline, 0, &one, 1), "bindings");
  say("graphics: %s, %d storage buffers", vgpu_adapter_name(), vgpu_most_buffers());
}

vui_next vui_host_begin(void (*wake)(void *), void *context) {
  enter();
  play.wake = wake, play.wake_context = context;
  say("begin");
  texted();
  return next();
}
void vui_host_end(void) { say("end"); }
vui_next vui_host_turn(void) {
  enter();
  play.turns++;
  return next();
}
vui_next vui_host_memory(void) {
  enter();
  play.memory++;
  say("memory");
  return next();
}
vui_next vui_host_wishes(void) {
  enter(); return next(); }

vui_next vui_host_surface(int32_t window, void *on, double width, double height, double scale, const double edges[4]) {
  enter();
  (void)window;
  if (!on) {
    say("surface gone");
    if (window_is.going) window_is.going(window_is.of);
    window_is.surface = NULL;
    return next();
  }
  play.width = width, play.height = height;
  memcpy(play.edges, edges, sizeof play.edges);
  if (on != window_is.surface) window_is.surface = on, window_is.number++;
  if (!surface) graphics();
  int32_t w = (int32_t)round(width * scale), h = (int32_t)round(height * scale);
  if (vgpu_surface_configure(surface, w, h, VGPU_FORMAT_BGRA8, 1, 2, 0)) say("FAILED configure: %s", vgpu_error());
  say("surface %gx%g at %g, %dx%d pixels, edges %g %g %g %g", width, height, scale, w, h, edges[0], edges[1], edges[2], edges[3]);
  changed = 1;
  draw();
  return next();
}

vui_next vui_host_picture(int32_t window, double time, double interval) {
  enter();
  (void)window;
  play.picture_time = time, play.interval = interval;
  if (play.front == VUI_HOST_BEHIND) say("FAILED a picture while behind");
  draw();
  return next();
}

vui_next vui_host_fingers(int32_t window, const vui_finger *all, int32_t n, int32_t mods) {
  enter();
  (void)window, (void)mods;
  for (int32_t i = 0; i < n; i++) {
    int at = -1, room = -1;
    for (int k = 0; k < FINGERS; k++) {
      if (fingers[k].id == all[i].id) at = k;
      if (!fingers[k].id) room = k;
    }
    if (all[i].what == VUI_TOUCH_BEGIN && at < 0) at = room;
    if (at < 0) continue;
    fingers[at].id = all[i].id, fingers[at].x = all[i].x, fingers[at].y = all[i].y;
    if (all[i].what != VUI_TOUCH_MOVE) say("finger %s at %g, %g, %.1f wide", (const char *[]){"", "begins", "", "ends", "broken off"}[all[i].what], all[i].x, all[i].y, all[i].width);
    play.fingers++;
    if (all[i].what < VUI_TOUCH_END) continue;
    fingers[at].id = 0;
    double b[4];
    box(b);
    if (all[i].what == VUI_TOUCH_END) play_focus(all[i].x >= b[0] && all[i].x < b[0] + b[2] && all[i].y >= b[1] && all[i].y < b[1] + b[3]);
  }
  changed = 1;
  return next();
}

vui_next vui_host_key(int32_t window, int32_t key, int32_t action, int32_t mods, int32_t code, const char *typed) {
  enter();
  (void)window, (void)typed;
  play.key = key;
  say("key %d %s, mods %d, code %d", key, action ? "down" : "up", mods, code);
  return next();
}

vui_next vui_host_text(int32_t window, int32_t what, const char *typed, const vui_places *p) {
  enter();
  (void)window;
  span at = p->replace_from >= 0 ? (span){p->replace_from, p->replace_to} : text.composed.from >= 0 ? text.composed : text.selected;
  if (what == VUI_TEXT_INSERT) copy_type(&text, typed, at);
  else if (what == VUI_TEXT_MARK) copy_compose(&text, typed, at, (span){p->from, p->to});
  else if (what == VUI_TEXT_UNMARK) copy_settle(&text);
  else copy_select(&text, (span){p->from, p->to});
  // An app may take something else than was typed: here no more than `most` units.
  if (play.most && text.count > play.most) copy_type(&text, "", (span){play.most, text.count});
  texted();
  say("text %s \"%s\": now \"%s\", selected %lld to %lld, composed %lld to %lld", (const char *[]){"mark", "insert", "unmark", "select"}[what], typed, shown,
      (long long)text.selected.from, (long long)text.selected.to, (long long)text.composed.from, (long long)text.composed.to);
  return next();
}
vui_next vui_host_edit(int32_t window, int32_t edit) {
  enter();
  (void)window;
  play.edit = edit;
  say("edit %d", edit);
  if (edit == VUI_EDIT_SELECT_ALL) copy_select(&text, (span){0, text.count}), texted();
  return next();
}

vui_next vui_host_keyboard(int32_t window, double height, double seconds) {
  enter();
  (void)window;
  play.keyboard = height;
  play.heights++;
  changed = 1;
  say("keyboard %g in %g s", height, seconds);
  return next();
}
vui_next vui_host_front(int32_t window, int32_t how) {
  enter();
  (void)window;
  play.front = how;
  say("front %d after %ld pictures", how, play.pictures);
  // (Settings would be written here.)
  if (how == VUI_HOST_BEHIND && window_is.going) window_is.going(window_is.of);
  else changed = 1;
  return next();
}
vui_next vui_host_back(int32_t window, int32_t what, double how_far, int32_t edge) {
  enter();
  (void)window, (void)what, (void)how_far, (void)edge;
  return next();
}
vui_next vui_host_link(int32_t window, const char *url) {
  enter();
  (void)window;
  play.linked++;
  changed = 1;
  say("link %s", url); // (a real app writes no link into a log)
  return next();
}

const vui_host_field *vui_host_field_now(int32_t window) {
  (void)window;
  if (!play.focused) return NULL;
  double b[4];
  box(b);
  field = (vui_host_field){.text = shown, .from = text.selected.from, .to = text.selected.to, .x = b[0] + 7 + 10 * (double)text.selected.to,
                           .y = b[1] + 6, .width = 2, .height = 32, .kind = play.kind,
                           .flags = (play.secret ? VUI_FIELD_SECRET : 0) | (play.lines ? VUI_FIELD_LINES : 0)};
  return &field;
}

void play_focus(int on) {
  if (play.focused == on) return;
  play.focused = on;
  changed = told_text = 1;
}
void play_text(const char *now) {
  int64_t n = (int64_t)strlen(now);
  copy_told(&text, now, 0, n, n);
  texted();
}
const char *play_shown(void) { return shown; }
