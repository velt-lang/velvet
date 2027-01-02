// parked/ios/play: a program that uses the platform's vui.h as Velvet does, in place of one in Velt until the compiler makes those for the iPhone. It
// shows all that it is told in plain rectangles through packages/gpu/native. Covered edges are dark red, the keyboard's top is a white line, each finger a square, the grey box a
// field with a block for each unit of its text and a yellow caret. A tap on the box gives it the focus, elsewhere takes it.
// It writes what it is told, a line each, to stderr and to the file PLAY_SAYS, which tour.m and the script read.
#include "play.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../../packages/gpu/native/gpu.h"
#include "../../../packages/platform/native/vui.h"
#include "../../../packages/platform/native/phone/copy.h"

play_state play = {.front = VUI_HOST_SEEN}; // what holds until it is told
static copy text = {.composed = {-1, -1}}; // without what is being composed
static char *composing, *shown; // UTF-8; `shown`: both together
static vui_window *window;
static int changed, resting;
static FILE *says;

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

static void must(const void *made, const char *what) {
  if (made) return;
  vui_host_fault(vgpu_error());
  say("FAILED %s: %s", what, vgpu_error());
  abort();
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
  if (play.front == VUI_HOST_BEHIND) say("FAILED a picture while behind");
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
  copy all_of = {.composed = {-1, -1}};
  copy_told(&all_of, shown, 0, 0, 0);
  span marked = {text.selected.from, text.selected.from + (all_of.count - text.count + text.selected.to - text.selected.from)};
  for (int64_t i = 0; i < all_of.count && i < 200; i++) {
    int composed = composing && i >= marked.from && i < marked.to;
    all[n++] = of(b[0] + 8 + 10 * (double)i, b[1] + 10, 8, 24, composed ? 0x80C0FF : 0xE0E0E0);
  }
  copy_free(&all_of);
  if (play.focused) all[n++] = of(b[0] + 7 + 10 * (double)(composing ? marked.to : text.selected.to), b[1] + 6, 2, 32, 0xFFE000);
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
  must(surface = vgpu_surface_new(vui_window_surface(window)), "surface");
  vgpu_shader *s = vgpu_shader_new(shader, strlen(shader));
  must(s, "shader");
  vgpu_pipeline_desc d = {.color_format = VGPU_FORMAT_BGRA8, .samples = 1, .strip = 1};
  must(pipeline = vgpu_pipeline_new(s, "corner", "colour", &d), "pipeline");
  must(numbers = vgpu_buffer_new(RECTS * sizeof(rect), VGPU_BUFFER_STORAGE), "buffer");
  vgpu_binding one = {.slot = 0, .kind = VGPU_BIND_BUFFER, .resource = numbers};
  must(bound = vgpu_bindings_new(pipeline, 0, &one, 1), "bindings");
  say("graphics: %s, %d storage buffers", vgpu_adapter_name(), vgpu_most_buffers());
}

// --- Its field. The platform is told after each change, as every field of Velvet's does.

static void tell_input(void) {
  free(shown);
  char *before = copy_text(&text, (span){0, text.selected.from}), *after = copy_text(&text, (span){text.selected.to, copy_end(&text)}), *all = copy_text(&text, (span){0, copy_end(&text)});
  const char *middle = composing;
  char *chosen = middle ? NULL : copy_text(&text, text.selected);
  asprintf(&shown, "%s%s%s", before, middle ? middle : chosen, after);
  double b[4];
  box(b);
  vui_window_set_text_kind(window, play.kind, (play.secret ? VUI_FIELD_SECRET : 0) | (play.lines ? VUI_FIELD_LINES : 0));
  // (Of a secret the platform is told nothing, as every field of Velvet's has it.)
  vui_window_set_text_input(window, play.focused, b[0] + 7 + 10 * (double)text.selected.to, b[1] + 6, 2, 32, play.secret ? "" : all, play.secret ? -1 : 0, text.selected.from, text.selected.to);
  free(before), free(after), free(all), free(chosen);
  changed = 1;
}
static void compose(const char *now) {
  free(composing);
  composing = now && *now ? strdup(now) : NULL;
}
static void typed(const vui_event *e) {
  span at = e->c >= 0 ? (span){e->c, e->d} : text.selected;
  if (e->kind == VUI_COMMIT) compose(NULL), copy_type(&text, e->text, at);
  else {
    if (e->c >= 0) copy_type(&text, "", at);
    compose(e->text);
  }
  // A program may take something else than was typed: here no more than `most` units.
  if (play.most && text.count > play.most) copy_type(&text, "", (span){play.most, text.count});
  tell_input();
  say("%s \"%s\" for %d to %d: now \"%s\"", e->kind == VUI_COMMIT ? "typed" : "composed", e->text, e->c, e->d, shown);
}

// --- What it is told.

static void finger(const vui_event *e) {
  if (e->a >= FINGERS) return;
  fingers[e->a].id = e->b < VUI_TOUCH_END, fingers[e->a].x = e->x, fingers[e->a].y = e->y;
  play.fingers++;
  if (e->b != VUI_TOUCH_MOVE) say("finger %d %s at %g, %g, %.1f wide, mods %d", e->a, (const char *[]){"", "begins", "", "ends", "broken off"}[e->b], e->x, e->y, e->w, e->c);
  if (e->b != VUI_TOUCH_END) return;
  double b[4];
  box(b);
  play_focus(e->x >= b[0] && e->x < b[0] + b[2] && e->y >= b[1] && e->y < b[1] + b[3]);
}
static void front(int how) {
  play.front = how;
  say("front %d after %ld pictures", how, play.pictures);
}
static void told(const vui_event *e) {
  static int paused, focused;
  switch (e->kind) {
    case VUI_RESIZE:
      play.width = e->x, play.height = e->y;
      if (vgpu_surface_configure(surface, (int32_t)round(e->x * e->z), (int32_t)round(e->y * e->z), VGPU_FORMAT_BGRA8, 1, 2, 0)) say("FAILED configure: %s", vgpu_error());
      say("size %gx%g at %g", e->x, e->y, e->z);
      break;
    case VUI_COVERED:
      if (play.keyboard != e->at_y) play.heights++;
      play.edges[0] = e->x, play.edges[1] = e->y, play.edges[2] = e->z, play.edges[3] = e->w, play.keyboard = e->at_y;
      say("covered %g %g %g %g, the keyboard %g in %g s", e->x, e->y, e->z, e->w, e->at_y, e->at_x);
      tell_input(); // (the caret is somewhere else)
      break;
    case VUI_PAUSED: paused = e->a, front(paused ? VUI_HOST_BEHIND : focused ? VUI_HOST_FRONT : VUI_HOST_SEEN); break;
    case VUI_FOCUS: focused = e->a, front(paused ? VUI_HOST_BEHIND : focused ? VUI_HOST_FRONT : VUI_HOST_SEEN); break;
    case VUI_MEMORY: play.memory++, say("memory"); break;
    case VUI_LINK: play.linked++, say("a link of %zu bytes", strlen(e->text)); break;
    case VUI_TOUCH: finger(e); break;
    case VUI_KEY: play.key = e->a, say("key %d %s, mods %d", e->a, e->b ? "down" : "up", e->c); break;
    case VUI_COMPOSE:
    case VUI_COMMIT: typed(e); break;
    case VUI_EDIT:
      play.edit = e->a, play.edits++, say("edit %d", e->a);
      if (e->a == VUI_EDIT_SELECT_ALL) copy_select(&text, (span){0, text.count}), tell_input();
      break;
    case VUI_DARK: say("dark %d", e->a); break;
    case VUI_LESS_TRANSPARENCY: play.plain = e->a, say("less transparency %d", e->a); break;
    case VUI_MORE_CONTRAST: play.contrast = e->a, say("more contrast %d", e->a); break;
    case VUI_TEXT_SCALE: play.scale = e->x, say("text %.2f times", e->x); break;
    case VUI_FRAME:
      play.picture_time = e->x, play.interval = e->y;
      draw();
      return;
    default: say("event %d", e->kind);
  }
  changed = 1;
}
static void turn(void *context) {
  (void)context;
  play.nested += resting;
  resting = 1;
  play.turns++;
  for (vui_event e = vui_next_event(); e.kind; e = vui_next_event()) told(&e);
  if (changed || play.moving) vui_window_request_frame(window);
  resting = 0;
}

int main(void) {
  if (vui_begin()) return 1;
  window = vui_window_open("Play", NAN, NAN, 400, 800, 2, 0);
  must(window, "a window");
  play.wake = vui_wake;
  graphics(); // before the system has given a surface
  tell_input();
  vui_window_set_visible(window, 1);
  vui_run(turn, NULL);
}

void play_focus(int on) {
  if (play.focused == on) return;
  play.focused = on;
  compose(NULL);
  tell_input();
}
void play_text(const char *now) {
  int64_t n = (int64_t)strlen(now);
  copy_told(&text, now, 0, n, n);
  tell_input();
}
const char *play_shown(void) { return shown; }
