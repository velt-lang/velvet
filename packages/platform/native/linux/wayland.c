// Windows on Wayland: a wl_surface each, with xdg-shell's role while it shows. The compositor decides a
// window's place and tells nobody, so a place is neither set nor known here.
#define _GNU_SOURCE
#include <errno.h>
#include <math.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include "libs.h"
#include "linux.h"
#include "protocols/fractional-scale-client.h"
#include "protocols/pointer-constraints-client.h"
#include "protocols/relative-pointer-client.h"
#include "protocols/text-input-client.h"
#include "protocols/viewporter-client.h"
#include "protocols/xdg-decoration-client.h"
#include "protocols/xdg-shell-client.h"

typedef struct {
  struct wl_surface *surface;
  struct xdg_surface *shell; // these three: only while it shows
  struct xdg_toplevel *top;
  struct zxdg_toplevel_decoration_v1 *bar;
  struct wp_viewport *viewport;
  struct wp_fractional_scale_v1 *fraction;
  struct wl_callback *frame;
  struct zwp_locked_pointer_v1 *locked;
  vui_handle handle;
  int configured, full, maximised, asks_resize, active;
  int stays;      // the compositor has nowhere to minimise it to
  int away, left; // it was minimised; and hasn't been the active one since
  uint32_t on; // the displays it shows on, by `output.bit`
  uint32_t mode; // the bar's, as the compositor has it
  int32_t wide, high; // of the last configure; 0: ours to choose
  double own_width, own_height; // when it is neither full screen nor maximised
} land;
static land *of(vui_window *w) { return w->own; }

static struct wl_display *display;
static struct wl_registry *registry;
static struct wl_compositor *compositor;
static struct wl_shm *shm;
static struct xdg_wm_base *base;
static struct wl_seat *seat;
static struct zxdg_decoration_manager_v1 *bars;
static struct wp_viewporter *viewporter;
static struct wp_fractional_scale_manager_v1 *fractions;
static struct zwp_relative_pointer_manager_v1 *relatives;
static struct zwp_pointer_constraints_v1 *constraints;
static int gone; // the compositor ended the connection

typedef struct output {
  struct output *next;
  struct wl_output *output;
  uint32_t name;
  int32_t scale, refresh; // mHz
  uint32_t bit;           // no other of now has it; 0: more displays than bits
} output;
static output *outputs;

// --- the pointer

static struct wl_pointer *pointer;
static struct zwp_relative_pointer_v1 *relative;
static struct wl_surface *cursor_surface;
static struct wl_cursor_theme *theme;
static int theme_scale;
static vui_window *over;
static uint32_t entered, pressed_serial;
static double at_x, at_y;
static int down; // how many buttons
// Of the last press, to count clicks.
static struct {
  uint32_t time, button;
  double x, y;
  int32_t count;
} press;
// A wl_pointer.frame's scroll, gathered.
static struct {
  double x, y;
  int32_t steps_x, steps_y; // 120 a step
  int source, stopped, any;
  uint32_t time;
} scroll;
static int gliding; // fingers scroll now

static void point(vui_window *w) {
  static const struct { const char *css, *names[3]; } shapes[] = {
      {"default", {"default", "left_ptr"}},      {"pointer", {"pointer", "hand2", "hand1"}},
      {"text", {"text", "xterm"}},               {"crosshair", {"crosshair", "cross"}},
      {"grab", {"grab", "openhand", "hand1"}},   {"grabbing", {"grabbing", "closedhand", "fleur"}},
      {"ew-resize", {"ew-resize", "sb_h_double_arrow"}}, {"ns-resize", {"ns-resize", "sb_v_double_arrow"}},
      {"nwse-resize", {"nwse-resize", "bottom_right_corner"}},
      {"nesw-resize", {"nesw-resize", "bottom_left_corner"}},
      {"not-allowed", {"not-allowed", "crossed_circle"}}, {"copy", {"copy", "dnd-copy"}},
      {"context-menu", {"context-menu", "left_ptr"}}};
  if (!pointer || over != w) return;
  if (w->locked) {
    wl_pointer_set_cursor(pointer, entered, NULL, 0, 0);
    return;
  }
  int scale = (int)ceil(w->scale);
  if (!theme || theme_scale != scale) {
    const char *size = getenv("XCURSOR_SIZE");
    int points = size ? atoi(size) : 0;
    if (theme) wl_cursor_theme_destroy(theme);
    theme = wl_cursor_theme_load(getenv("XCURSOR_THEME"), (points > 0 ? points : 24) * scale, shm);
    theme_scale = scale;
  }
  struct wl_cursor *c = NULL;
  for (size_t i = 0; theme && i < sizeof shapes / sizeof *shapes; i++) {
    if (strcmp(shapes[i].css, w->cursor)) continue;
    for (int k = 0; !c && k < 3 && shapes[i].names[k]; k++) c = wl_cursor_theme_get_cursor(theme, shapes[i].names[k]);
  }
  if (!c && theme) c = wl_cursor_theme_get_cursor(theme, "left_ptr");
  if (!c) return; // no theme: the compositor's own stays
  struct wl_cursor_image *image = c->images[0];
  if (!cursor_surface) cursor_surface = wl_compositor_create_surface(compositor);
  wl_pointer_set_cursor(pointer, entered, cursor_surface, (int32_t)image->hotspot_x / scale,
                        (int32_t)image->hotspot_y / scale);
  wl_surface_set_buffer_scale(cursor_surface, scale);
  wl_surface_attach(cursor_surface, wl_cursor_image_get_buffer(image), 0, 0);
  wl_surface_damage_buffer(cursor_surface, 0, 0, INT32_MAX, INT32_MAX);
  wl_surface_commit(cursor_surface);
}

vui_window *vui_wayland_window(struct wl_surface *s) {
  // The surface may be one that we just gave up, or the cursor's.
  for (vui_window *w = vui_windows; s && w; w = w->next) if (w->on == &vui_wayland.windows && of(w)->surface == s) return w;
  return NULL;
}
static void pointed(void) {
  if (!vui_bar_pointer(over, at_x, at_y)) vui_told_pointer(over, at_x, at_y, vui_wayland_mods(), !down);
}
static void pointer_enter(void *data, struct wl_pointer *p, uint32_t serial, struct wl_surface *s, wl_fixed_t x,
                          wl_fixed_t y) {
  (void)data; (void)p;
  over = vui_wayland_window(s);
  entered = serial;
  at_x = wl_fixed_to_double(x);
  at_y = wl_fixed_to_double(y);
  if (!over) return;
  point(over);
  pointed();
}
static void pointer_leave(void *data, struct wl_pointer *p, uint32_t serial, struct wl_surface *s) {
  (void)data; (void)p; (void)serial; (void)s;
  if (over) {
    vui_bar_left(over);
    vui_told_pointer_left(over);
  }
  over = NULL;
  gliding = 0;
}
static void pointer_motion(void *data, struct wl_pointer *p, uint32_t time, wl_fixed_t x, wl_fixed_t y) {
  (void)data; (void)p; (void)time;
  at_x = wl_fixed_to_double(x);
  at_y = wl_fixed_to_double(y);
  if (over) pointed();
}
static void pointer_button(void *data, struct wl_pointer *p, uint32_t serial, uint32_t time, uint32_t button,
                           uint32_t state) {
  (void)data; (void)p;
  // BTN_LEFT, RIGHT, MIDDLE, SIDE, EXTRA and so on follow each other: ours are in the same order.
  int32_t n = (int32_t)button - 0x110;
  int on = state == WL_POINTER_BUTTON_STATE_PRESSED;
  down += on ? 1 : down > 0 ? -1 : 0;
  if (!over || n < 0) return;
  if (on) {
    int again = press.button == button && time - press.time < 400 && hypot(at_x - press.x, at_y - press.y) < 4;
    press.count = again ? press.count + 1 : 1;
    press.time = time;
    press.button = button;
    press.x = at_x;
    press.y = at_y;
    vui_wayland_pressed(serial);
  }
  if (!vui_bar_button(over, n, on, at_x, at_y, press.count)) vui_told_button(over, n, on, at_x, at_y, vui_wayland_mods(), press.count);
}
static void pointer_axis(void *data, struct wl_pointer *p, uint32_t time, uint32_t axis, wl_fixed_t value) {
  (void)data; (void)p;
  *(axis == WL_POINTER_AXIS_VERTICAL_SCROLL ? &scroll.y : &scroll.x) -= wl_fixed_to_double(value);
  scroll.time = time;
  scroll.any = 1;
}
static void pointer_frame(void *data, struct wl_pointer *p) {
  (void)data; (void)p;
  int wheel = scroll.source == WL_POINTER_AXIS_SOURCE_WHEEL || scroll.source == WL_POINTER_AXIS_SOURCE_WHEEL_TILT;
  if (over && (scroll.any || (scroll.stopped && gliding))) {
    vui_event e = {.a = !wheel, .c = vui_wayland_mods(), .at_x = at_x, .at_y = at_y, .x = scroll.x, .y = scroll.y,
                   .z = vui_now()};
    if (wheel) {
      // As on the other systems: 16 points a line, a step is three of them.
      if (scroll.steps_x) e.x = -scroll.steps_x / 120.0 * 48;
      if (scroll.steps_y) e.y = -scroll.steps_y / 120.0 * 48;
      e.b = VUI_PHASE_NONE;
    } else {
      e.b = scroll.stopped ? VUI_PHASE_END : gliding ? VUI_PHASE_MOVE : VUI_PHASE_BEGIN;
      gliding = !scroll.stopped;
    }
    vui_told_scroll(over, e);
  }
  memset(&scroll, 0, sizeof scroll);
}
static void pointer_source(void *data, struct wl_pointer *p, uint32_t source) {
  (void)data; (void)p;
  scroll.source = (int)source;
}
static void pointer_stop(void *data, struct wl_pointer *p, uint32_t time, uint32_t axis) {
  (void)data; (void)p; (void)axis;
  scroll.time = time;
  scroll.stopped = 1;
}
static void pointer_discrete(void *data, struct wl_pointer *p, uint32_t axis, int32_t steps) {
  (void)data; (void)p;
  *(axis == WL_POINTER_AXIS_VERTICAL_SCROLL ? &scroll.steps_y : &scroll.steps_x) += steps * 120;
}
static void pointer_value120(void *data, struct wl_pointer *p, uint32_t axis, int32_t value) {
  (void)data; (void)p;
  *(axis == WL_POINTER_AXIS_VERTICAL_SCROLL ? &scroll.steps_y : &scroll.steps_x) += value;
}
static const struct wl_pointer_listener on_pointer = {
    .enter = pointer_enter, .leave = pointer_leave, .motion = pointer_motion, .button = pointer_button,
    .axis = pointer_axis, .frame = pointer_frame, .axis_source = pointer_source, .axis_stop = pointer_stop,
    .axis_discrete = pointer_discrete, .axis_value120 = pointer_value120};

static void moved(void *data, struct zwp_relative_pointer_v1 *p, uint32_t high, uint32_t low, wl_fixed_t x,
                  wl_fixed_t y, wl_fixed_t raw_x, wl_fixed_t raw_y) {
  (void)data; (void)p; (void)high; (void)low;
  if (!over) return;
  vui_told_delta(over, wl_fixed_to_double(x), wl_fixed_to_double(y), wl_fixed_to_double(raw_x),
                 wl_fixed_to_double(raw_y), vui_wayland_mods());
}
static const struct zwp_relative_pointer_v1_listener on_relative = {.relative_motion = moved};

// --- the keyboard

static struct wl_keyboard *keyboard;
static struct xkb_context *xkb;
static struct xkb_keymap *keymap;
static struct xkb_state *keys, *printed; // `printed`: to ask what a key types with others held
static uint32_t held_mods, held_group;
static vui_window *typing;
static int32_t repeat_rate = 25, repeat_delay = 400, repeating; // `repeating`: which start of it this is
static uint32_t repeated;

void vui_wayland_pressed(uint32_t serial) {
  pressed_serial = serial;
  vui_wayland_clip_input(serial);
}

int32_t vui_wayland_mods(void) {
  static const char *const names[] = {XKB_MOD_NAME_SHIFT, XKB_MOD_NAME_CTRL, XKB_MOD_NAME_ALT,
                                      XKB_MOD_NAME_LOGO, XKB_MOD_NAME_CAPS, XKB_MOD_NAME_NUM};
  int32_t mods = 0;
  for (int i = 0; keys && i < 6; i++) {
    if (xkb_state_mod_name_is_active(keys, names[i], XKB_STATE_MODS_EFFECTIVE) > 0) mods |= 1 << i;
  }
  return mods;
}
static uint32_t symbol(uint32_t mods, void *code) {
  xkb_state_update_mask(printed, mods, 0, 0, 0, 0, held_group);
  return xkb_state_key_get_one_sym(printed, *(uint32_t *)code + 8);
}
static void tell_key(uint32_t code, int32_t action) {
  char text[64] = "";
  if (keys && action) xkb_state_key_get_utf8(keys, code + 8, text, sizeof text);
  if (printed && action) vui_key_symbols((int32_t)code, held_mods, symbol, &code);
  if (typing) vui_told_key(typing, (int32_t)code, action, vui_wayland_mods(), text);
}
static void repeat(vui_window *w, int32_t n) {
  (void)w;
  if (n != repeating || !typing) return;
  tell_key(repeated, 2);
  vui_after(1.0 / repeat_rate, NULL, repeat, n);
}
static void keyboard_keymap(void *data, struct wl_keyboard *k, uint32_t format, int32_t fd, uint32_t size) {
  (void)data; (void)k;
  char *text = format == WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1 ? mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0) : MAP_FAILED;
  if (text != MAP_FAILED) {
    if (!xkb) xkb = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    xkb_state_unref(keys);
    xkb_state_unref(printed);
    xkb_keymap_unref(keymap);
    keymap = xkb_keymap_new_from_buffer(xkb, text, strnlen(text, size), XKB_KEYMAP_FORMAT_TEXT_V1,
                                        XKB_KEYMAP_COMPILE_NO_FLAGS);
    keys = keymap ? xkb_state_new(keymap) : NULL;
    printed = keymap ? xkb_state_new(keymap) : NULL;
    munmap(text, size);
  }
  close(fd);
}
static void keyboard_enter(void *data, struct wl_keyboard *k, uint32_t serial, struct wl_surface *s,
                           struct wl_array *held) {
  // What is held already was pressed elsewhere: its release isn't told either.
  (void)data; (void)k; (void)serial; (void)held;
  typing = vui_wayland_window(s);
  if (typing) vui_told_keyboard(typing, 1);
}
static void keyboard_leave(void *data, struct wl_keyboard *k, uint32_t serial, struct wl_surface *s) {
  (void)data; (void)k; (void)serial; (void)s;
  repeating++;
  vui_window *w = typing;
  typing = NULL;
  if (w) vui_told_keyboard(w, 0);
}
static void keyboard_key(void *data, struct wl_keyboard *k, uint32_t serial, uint32_t time, uint32_t code,
                         uint32_t state) {
  (void)data; (void)k; (void)time;
  int on = state == WL_KEYBOARD_KEY_STATE_PRESSED;
  if (on) vui_wayland_clip_input(serial);
  tell_key(code, on);
  if (on && repeat_rate > 0 && keymap && xkb_keymap_key_repeats(keymap, code + 8)) {
    repeated = code;
    vui_after(repeat_delay / 1000.0, NULL, repeat, ++repeating);
  } else if (!on && code == repeated) {
    repeating++;
  }
}
static void keyboard_modifiers(void *data, struct wl_keyboard *k, uint32_t serial, uint32_t depressed,
                               uint32_t latched, uint32_t locked, uint32_t group) {
  (void)data; (void)k; (void)serial;
  if (keys) xkb_state_update_mask(keys, depressed, latched, locked, 0, 0, group);
  held_mods = depressed | latched | locked;
  held_group = group;
}
static void keyboard_repeat(void *data, struct wl_keyboard *k, int32_t rate, int32_t delay) {
  (void)data; (void)k;
  repeat_rate = rate;
  repeat_delay = delay;
}
static const struct wl_keyboard_listener on_keyboard = {
    .keymap = keyboard_keymap, .enter = keyboard_enter, .leave = keyboard_leave, .key = keyboard_key,
    .modifiers = keyboard_modifiers, .repeat_info = keyboard_repeat};

static void seat_can(void *data, struct wl_seat *s, uint32_t can) {
  (void)data;
  if ((can & WL_SEAT_CAPABILITY_POINTER) && !pointer) {
    pointer = wl_seat_get_pointer(s);
    wl_pointer_add_listener(pointer, &on_pointer, NULL);
    vui_wayland_pinch(pointer);
    if (relatives) {
      relative = zwp_relative_pointer_manager_v1_get_relative_pointer(relatives, pointer);
      zwp_relative_pointer_v1_add_listener(relative, &on_relative, NULL);
    }
  } else if (!(can & WL_SEAT_CAPABILITY_POINTER) && pointer) {
    // The mouse was pulled out, and nobody tells of what it held.
    for (vui_window *w = vui_windows; w; w = w->next) {
      if (w->on != &vui_wayland.windows) continue;
      vui_window_lock_pointer(w, 0);
      for (int32_t i = 0; i < VUI_BUTTONS; i++) {
        if (w->buttons[i]) vui_told_button(w, i, 0, w->pointer_x, w->pointer_y, vui_wayland_mods(), 0);
      }
    }
    pointer_leave(NULL, pointer, 0, NULL);
    vui_wayland_pinch(NULL);
    if (relative) zwp_relative_pointer_v1_destroy(relative);
    wl_pointer_destroy(pointer);
    relative = NULL;
    pointer = NULL;
    down = 0;
  }
  vui_wayland_touch(can & WL_SEAT_CAPABILITY_TOUCH ? s : NULL);
  if ((can & WL_SEAT_CAPABILITY_KEYBOARD) && !keyboard) {
    keyboard = wl_seat_get_keyboard(s);
    wl_keyboard_add_listener(keyboard, &on_keyboard, NULL);
  } else if (!(can & WL_SEAT_CAPABILITY_KEYBOARD) && keyboard) {
    wl_keyboard_destroy(keyboard);
    keyboard = NULL;
    keyboard_leave(NULL, NULL, 0, NULL);
  }
}
static void seat_name(void *data, struct wl_seat *s, const char *name) { (void)data; (void)s; (void)name; }
static const struct wl_seat_listener on_seat = {.capabilities = seat_can, .name = seat_name};

// --- displays

static void output_geometry(void *data, struct wl_output *o, int32_t x, int32_t y, int32_t w, int32_t h, int32_t sub,
                            const char *make, const char *model, int32_t turn) {
  (void)data; (void)o; (void)x; (void)y; (void)w; (void)h; (void)sub; (void)make; (void)model; (void)turn;
}
static void output_mode(void *data, struct wl_output *o, uint32_t flags, int32_t w, int32_t h, int32_t refresh) {
  (void)o; (void)w; (void)h;
  if (flags & WL_OUTPUT_MODE_CURRENT) ((output *)data)->refresh = refresh;
}
// Another scale, but no other size in points. The program draws it with the next turn and not in one of its own: who tells
// of a scale goes through all windows, and a turn may close any of them.
static void scaled(vui_window *w, double scale) {
  int resizing = w->resizing;
  w->resizing = 0;
  vui_told_size(w, w->width, w->height, scale);
  w->resizing = resizing;
}
// Without fractional scales: that of the display it shows on, the largest of several. None: as it was.
static void look_at_scale(vui_window *w) {
  land *l = of(w);
  int32_t scale = 0;
  for (output *o = outputs; o; o = o->next) if (l->on & o->bit && o->scale > scale) scale = o->scale;
  if (l->fraction || !scale || scale == w->scale) return;
  // A viewport does it better: the one drawn before the change needs no size that `scale` divides.
  if (!l->viewport) wl_surface_set_buffer_scale(l->surface, scale);
  scaled(w, scale);
}
static void output_done(void *data, struct wl_output *o) {
  (void)o;
  // The user gave it another scale.
  for (vui_window *w = vui_windows; w; w = w->next) {
    if (w->on == &vui_wayland.windows && of(w)->on & ((output *)data)->bit) look_at_scale(w);
  }
}
static void output_scale(void *data, struct wl_output *o, int32_t scale) { (void)o; ((output *)data)->scale = scale; }
static const struct wl_output_listener on_output = {
    .geometry = output_geometry, .mode = output_mode, .done = output_done, .scale = output_scale};

static uint32_t bit_of(struct wl_output *of_it) {
  for (output *o = outputs; o; o = o->next) if (o->output == of_it) return o->bit;
  return 0;
}
static void surface_enter(void *data, struct wl_surface *s, struct wl_output *o) {
  (void)s;
  of(data)->on |= bit_of(o);
  look_at_scale(data);
}
static void surface_leave(void *data, struct wl_surface *s, struct wl_output *o) {
  (void)s;
  of(data)->on &= ~bit_of(o);
  look_at_scale(data);
}
static const struct wl_surface_listener on_surface = {.enter = surface_enter, .leave = surface_leave};

static void fraction(void *data, struct wp_fractional_scale_v1 *f, uint32_t scale) {
  (void)f;
  scaled(data, scale / 120.0);
}
static const struct wp_fractional_scale_v1_listener on_fraction = {.preferred_scale = fraction};

// --- what is there

static void ping(void *data, struct xdg_wm_base *b, uint32_t serial) {
  (void)data;
  xdg_wm_base_pong(b, serial);
}
static const struct xdg_wm_base_listener on_base = {.ping = ping};

static uint32_t least(uint32_t a, uint32_t b) { return a < b ? a : b; }
static void there_is(void *data, struct wl_registry *r, uint32_t name, const char *kind, uint32_t version) {
  (void)data;
#define IS(interface) (!strcmp(kind, interface##_interface.name))
#define BIND(interface, most) wl_registry_bind(r, name, &interface##_interface, least(version, most))
  if (IS(wl_compositor)) compositor = BIND(wl_compositor, 4);
  else if (IS(wl_shm)) shm = BIND(wl_shm, 1);
  else if (IS(zxdg_decoration_manager_v1)) bars = BIND(zxdg_decoration_manager_v1, 1);
  else if (IS(wp_viewporter)) viewporter = BIND(wp_viewporter, 1);
  else if (IS(wp_fractional_scale_manager_v1)) fractions = BIND(wp_fractional_scale_manager_v1, 1);
  else if (IS(zwp_relative_pointer_manager_v1)) relatives = BIND(zwp_relative_pointer_manager_v1, 1);
  else if (!strcmp(kind, "zwp_pointer_gestures_v1")) vui_wayland_pinch_start(r, name);
  else if (IS(wl_data_device_manager)) vui_wayland_clip_start(r, name, version);
  else if (IS(zwp_text_input_manager_v3)) vui_wayland_text_start(r, name);
  else if (IS(zwp_pointer_constraints_v1)) constraints = BIND(zwp_pointer_constraints_v1, 1);
  else if (IS(xdg_wm_base)) {
    base = BIND(xdg_wm_base, 5);
    xdg_wm_base_add_listener(base, &on_base, NULL);
  } else if (IS(wl_seat) && !seat) {
    seat = BIND(wl_seat, 8);
  } else if (IS(wl_output)) {
    output *o = calloc(1, sizeof *o);
    uint32_t taken = 0;
    for (output *other = outputs; other; other = other->next) taken |= other->bit;
    *o = (output){.next = outputs, .output = BIND(wl_output, 2), .name = name, .scale = 1, .refresh = 60000, .bit = ~taken & (taken + 1)};
    outputs = o;
    wl_output_add_listener(o->output, &on_output, o);
  }
#undef IS
#undef BIND
}
static void is_gone(void *data, struct wl_registry *r, uint32_t name) {
  (void)data; (void)r;
  for (output **at = &outputs; *at; at = &(*at)->next) {
    output *o = *at;
    if (o->name != name) continue;
    *at = o->next;
    // It was unplugged. The compositor says where its windows went; not every one says that they left it.
    for (vui_window *w = vui_windows; w; w = w->next) {
      if (w->on != &vui_wayland.windows) continue;
      of(w)->on &= ~o->bit;
      look_at_scale(w);
    }
    wl_output_destroy(o->output);
    free(o);
    return;
  }
}
static const struct wl_registry_listener on_registry = {.global = there_is, .global_remove = is_gone};

static int start(void) {
  if (!vui_load_wayland()) return 0;
  display = wl_display_connect(NULL);
  if (!display) return 0;
  registry = wl_display_get_registry(display);
  wl_registry_add_listener(registry, &on_registry, NULL);
  wl_display_roundtrip(display);
  if (!compositor || !shm || !base) {
    wl_display_disconnect(display);
    display = NULL;
    return 0;
  }
  // After all of them are known: the pointer needs `relatives`.
  if (seat) wl_seat_add_listener(seat, &on_seat, NULL);
  if (seat) vui_wayland_text_seat(seat);
  if (seat) vui_wayland_clip_seat(seat);
  wl_display_roundtrip(display);
  return 1;
}

// --- the loop

static int failed(void) {
  if (gone || !wl_display_get_error(display)) return gone;
  gone = 1;
  fprintf(stderr, "velvet: the Wayland compositor ended the connection: %s\n", strerror(wl_display_get_error(display)));
  for (vui_window *w = vui_windows; w; w = w->next) if (w->on == &vui_wayland.windows) vui_told_close(w);
  return 1;
}
static int file(void) { return gone ? -1 : wl_display_get_fd(display); }
static void prepare(void) {
  while (!failed() && wl_display_prepare_read(display)) wl_display_dispatch_pending(display);
  if (!gone) wl_display_flush(display);
}
static void take(int ready) {
  if (gone) return;
  if (ready) wl_display_read_events(display);
  else wl_display_cancel_read(display);
  wl_display_dispatch_pending(display);
  failed();
}

// --- windows

static void stretch(vui_window *w) {
  // What is drawn has `scale` pixels a point, which this makes the size in points again.
  if (of(w)->viewport) wp_viewport_set_destination(of(w)->viewport, (int32_t)round(w->width), (int32_t)round(w->height));
}
static void sized(vui_window *w, double width, double height) {
  double before_w = w->width, before_h = w->height;
  w->width = width;
  w->height = height;
  stretch(w);
  w->width = before_w;
  w->height = before_h;
  vui_told_size(w, width, height, w->scale);
}

static void top_configure(void *data, struct xdg_toplevel *t, int32_t width, int32_t height, struct wl_array *states) {
  (void)t;
  land *l = of(data);
  l->wide = width;
  l->high = height;
  l->full = l->maximised = l->asks_resize = l->active = 0;
  uint32_t *s;
  wl_array_for_each(s, states) {
    if (*s == XDG_TOPLEVEL_STATE_FULLSCREEN) l->full = 1;
    if (*s == XDG_TOPLEVEL_STATE_MAXIMIZED) l->maximised = 1;
    if (*s == XDG_TOPLEVEL_STATE_RESIZING) l->asks_resize = 1;
    if (*s == XDG_TOPLEVEL_STATE_ACTIVATED) l->active = 1;
  }
}
static void top_close(void *data, struct xdg_toplevel *t) {
  (void)t;
  vui_told_close(data);
}
static void top_bounds(void *data, struct xdg_toplevel *t, int32_t width, int32_t height) {
  (void)data; (void)t; (void)width; (void)height;
}
static void top_can(void *data, struct xdg_toplevel *t, struct wl_array *all) {
  (void)t;
  land *l = of(data);
  l->stays = 1;
  uint32_t *can;
  wl_array_for_each(can, all) if (*can == XDG_TOPLEVEL_WM_CAPABILITIES_MINIMIZE) l->stays = 0;
}
static const struct xdg_toplevel_listener on_top = {
    .configure = top_configure, .close = top_close, .configure_bounds = top_bounds, .wm_capabilities = top_can};

static int is_open(const vui_window *was, int64_t number) {
  for (vui_window *w = vui_windows; w; w = w->next) if (w == was && w->number == number) return 1;
  return 0;
}
static void configure(void *data, struct xdg_surface *s, uint32_t serial) {
  vui_window *w = data;
  int64_t number = w->number;
  land *l = of(w);
  xdg_surface_ack_configure(s, serial);
  w->resizing = l->asks_resize;
  int was = w->maximised;
  vui_told_maximised(w, l->maximised); // before the size that comes with it
  if (!is_open(w, number)) return;
  w->elsewhere = l->full;
  // Without a size it is the window's to choose: it stays as it is, and back from maximised or full screen it has its own.
  if (!l->full && !w->full && (l->maximised || !was) && l->wide <= 0) sized(w, w->width, w->height);
  else sized(w, l->wide > 0 ? l->wide : l->own_width, l->high > 0 ? l->high : l->own_height);
  // The program drew the new size in a turn if the user drags an edge, and may have closed the window in it.
  if (!is_open(w, number)) return;
  w->elsewhere = 0;
  if (!l->full && !w->full && !l->maximised) {
    l->own_width = w->width;
    l->own_height = w->height;
  }
  if (!l->configured) {
    // The first: from now on it may be drawn.
    l->configured = 1;
    l->handle.shown = 1;
    vui_told_size_again(w);
  }
  if (!l->active) {
    l->left = 1;
  } else if (l->away && l->left) {
    l->away = 0;
    vui_told_minimised(w, 0);
  }
  if (l->full != w->full && (!w->changing || l->full == w->want_full)) vui_told_full(w, l->full);
}
static const struct xdg_surface_listener on_shell = {.configure = configure};

static void bar_mode(void *data, struct zxdg_toplevel_decoration_v1 *d, uint32_t mode) {
  (void)d;
  of(data)->mode = mode;
}
static const struct zxdg_toplevel_decoration_v1_listener on_bar = {.configure = bar_mode};
// The compositor's bar, until the program has drawn one of its own. (Some never draw one.)
static void parts(vui_window *w) {
  if (!of(w)->bar) return;
  zxdg_toplevel_decoration_v1_set_mode(of(w)->bar, w->title_bar == 2 || w->parts
                                                       ? ZXDG_TOPLEVEL_DECORATION_V1_MODE_CLIENT_SIDE
                                                       : ZXDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE);
}
static int has_bar(vui_window *w) { return of(w)->mode == ZXDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE; }
// The compositor never says that a window is minimised, only that it is or isn't the active one: it counts as away once it
// is asked for, and as back when it is active again. (One that says nothing of what it can do is believed to do it.)
static void minimise(vui_window *w) {
  land *l = of(w);
  if (!l->top || l->stays) return;
  xdg_toplevel_set_minimized(l->top);
  l->away = 1;
  l->left = !l->active;
  vui_told_minimised(w, 1);
}
static void maximise(vui_window *w, int on) {
  if (!of(w)->top) return;
  if (on) xdg_toplevel_set_maximized(of(w)->top);
  else xdg_toplevel_unset_maximized(of(w)->top);
}
static void *surface(vui_window *w) { return &of(w)->handle; }

// The parts that take the pointer; what is beside them goes to the window behind.
static void solid(vui_window *w) {
  struct wl_region *region = NULL; // all of it
  if (w->solids >= 0) region = wl_compositor_create_region(compositor);
  for (int32_t i = 0; i < w->solids; i++) {
    // Its edges, and not its size, to whole points: parts that meet leave no gap.
    const double *p = w->solid + 4 * i;
    int32_t left = (int32_t)round(p[0]), top = (int32_t)round(p[1]);
    wl_region_add(region, left, top, (int32_t)round(p[0] + p[2]) - left, (int32_t)round(p[1] + p[3]) - top);
  }
  wl_surface_set_input_region(of(w)->surface, region);
  if (region) wl_region_destroy(region);
  if (of(w)->configured) wl_surface_commit(of(w)->surface); // until then `show` does it
}

static int open(vui_window *w) {
  land *l = w->own = calloc(1, sizeof *l);
  l->own_width = w->width;
  l->own_height = w->height;
  w->x = w->y = 0;
  // Every surface may be clear here, and none may ask to stay above.
  w->flags = w->wanted & VUI_WINDOW_CLEAR;
  l->surface = wl_compositor_create_surface(compositor);
  wl_surface_add_listener(l->surface, &on_surface, w);
  if (viewporter) l->viewport = wp_viewporter_get_viewport(viewporter, l->surface);
  if (viewporter && fractions) {
    l->fraction = wp_fractional_scale_manager_v1_get_fractional_scale(fractions, l->surface);
    wp_fractional_scale_v1_add_listener(l->fraction, &on_fraction, w);
  }
  l->handle = (vui_handle){.kind = VUI_HANDLE_WAYLAND, .display = display, .surface = l->surface};
  return 1;
}
static void lock(vui_window *w, int on);
static void hide(vui_window *w) {
  land *l = of(w);
  if (!l->top) return;
  if (l->locked) lock(w, 0);
  if (l->bar) zxdg_toplevel_decoration_v1_destroy(l->bar);
  xdg_toplevel_destroy(l->top);
  xdg_surface_destroy(l->shell);
  l->bar = NULL;
  l->top = NULL;
  l->shell = NULL;
  l->configured = l->active = l->stays = l->away = 0;
  l->handle.shown = 0;
  wl_surface_attach(l->surface, NULL, 0, 0);
  wl_surface_commit(l->surface);
}
static void limits(vui_window *w) {
  if (!of(w)->top) return;
  xdg_toplevel_set_min_size(of(w)->top, (int32_t)ceil(w->min_width), (int32_t)ceil(w->min_height));
}
// A message holds 4096 bytes, and one that is longer ends the connection. Nobody shows as many letters as these.
static void title(vui_window *w) {
  char some[1024];
  if (!of(w)->top) return;
  size_t n = strlen(w->title);
  if (n >= sizeof some) {
    n = sizeof some - 1;
    while (n && ((uint8_t)w->title[n] & 0xC0) == 0x80) n--; // no part of a character
  }
  memcpy(some, w->title, n);
  some[n] = 0;
  xdg_toplevel_set_title(of(w)->top, some);
}
// Tells of what comes until `is` holds, for so many seconds at most.
static void wait_for(const int *is, double seconds) {
  double until = vui_now() + seconds;
  while (!*is && !failed()) {
    if (wl_display_prepare_read(display)) {
      wl_display_dispatch_pending(display);
      continue;
    }
    wl_display_flush(display);
    double left = until - vui_now();
    struct pollfd fd = {.fd = wl_display_get_fd(display), .events = POLLIN};
    if (left > 0 && poll(&fd, 1, (int)ceil(left * 1000)) > 0) wl_display_read_events(display);
    else wl_display_cancel_read(display);
    wl_display_dispatch_pending(display);
    if (left <= 0) return;
  }
}
static void show(vui_window *w, int visible) {
  land *l = of(w);
  if (!visible) {
    hide(w);
    return;
  }
  if (l->away) hide(w); // no program may take it back: it comes as a new one
  if (l->top || gone) return;
  l->shell = xdg_wm_base_get_xdg_surface(base, l->surface);
  xdg_surface_add_listener(l->shell, &on_shell, w);
  l->top = xdg_surface_get_toplevel(l->shell);
  xdg_toplevel_add_listener(l->top, &on_top, w);
  xdg_toplevel_set_app_id(l->top, program_invocation_short_name);
  if (w->want_max) xdg_toplevel_set_maximized(l->top);
  if (bars) {
    l->bar = zxdg_decoration_manager_v1_get_toplevel_decoration(bars, l->top);
    zxdg_toplevel_decoration_v1_add_listener(l->bar, &on_bar, w);
    parts(w);
  }
  title(w);
  limits(w);
  wl_surface_commit(l->surface);
  // Until the compositor has answered, what is drawn would end the connection. One that is slow or stands still answers
  // later, and the window is drawn then.
  wait_for(&l->configured, 1);
}
static void close_window(vui_window *w) {
  land *l = of(w);
  hide(w);
  vui_wayland_text_closed(w);
  vui_wayland_touch_closed(w);
  vui_wayland_drop_closed(w);
  vui_bar_closed(w);
  if (over == w) over = NULL;
  if (typing == w) typing = NULL;
  if (l->frame) wl_callback_destroy(l->frame);
  if (l->fraction) wp_fractional_scale_v1_destroy(l->fraction);
  if (l->viewport) wp_viewport_destroy(l->viewport);
  wl_surface_destroy(l->surface);
  free(l);
}
static void size(vui_window *w, double width, double height) {
  if (w->full) {
    of(w)->own_width = width; // once it is out
    of(w)->own_height = height;
    return;
  }
  of(w)->own_width = round(width);
  of(w)->own_height = round(height);
  sized(w, round(width), round(height));
}
static void place(vui_window *w, double x, double y) { (void)w; (void)x; (void)y; }
// An app may not take the keyboard here: a new window gets it by the compositor's own rule.
static void focus(vui_window *w) { (void)w; }

static void not_full(vui_window *w, int32_t on) {
  if (w->changing && w->want_full == on) vui_told_full(w, of(w)->full);
}
static void full(vui_window *w, int on) {
  if (!of(w)->top) return;
  if (on) xdg_toplevel_set_fullscreen(of(w)->top, NULL);
  else xdg_toplevel_unset_fullscreen(of(w)->top);
  vui_after(2, w, not_full, on); // a compositor may refuse without a word
}
static void drag(vui_window *w) {
  if (!of(w)->top || !seat) return;
  xdg_toplevel_move(of(w)->top, seat, pressed_serial);
  down = 0; // the compositor keeps the release
}

static void framed(void *data, struct wl_callback *c, uint32_t time) {
  (void)time;
  vui_window *w = data;
  wl_callback_destroy(c);
  of(w)->frame = NULL;
  // Of the fastest display it shows on.
  int32_t refresh = 0;
  for (output *o = outputs; o; o = o->next) if (of(w)->on & o->bit && o->refresh > refresh) refresh = o->refresh;
  double interval = refresh ? 1000.0 / refresh : 1 / 60.0;
  vui_told_frame(w, vui_now() + interval, interval);
}
static const struct wl_callback_listener on_frame = {.done = framed};
static void frame(vui_window *w) {
  land *l = of(w);
  if (!l->configured || l->frame) return;
  l->frame = wl_surface_frame(l->surface);
  wl_callback_add_listener(l->frame, &on_frame, w);
  wl_surface_commit(l->surface);
}

static void lock(vui_window *w, int on) {
  land *l = of(w);
  if (l->locked) zwp_locked_pointer_v1_destroy(l->locked);
  l->locked = on && constraints && pointer
                  ? zwp_pointer_constraints_v1_lock_pointer(constraints, l->surface, pointer, NULL,
                                                            ZWP_POINTER_CONSTRAINTS_V1_LIFETIME_PERSISTENT)
                  : NULL;
  point(w);
}

const linux_system vui_wayland = {
    .windows = {.open = open, .close = close_window, .show = show, .focus = focus, .minimise = minimise, .title = title, .size = size,
                .limits = limits, .place = place, .full = full, .drag = drag, .cursor = point, .frame = frame,
                .lock = lock, .surface = surface, .has_bar = has_bar, .maximise = maximise, .parts = parts, .solid = solid,
                .files = vui_wayland_drop_changed,
                .text = vui_wayland_text, .set_clipboard = vui_wayland_clip_set,
                .ask_clipboard = vui_wayland_clip_ask, .clipboard_over = vui_clip_over},
    .start = start, .fd = file, .prepare = prepare, .read = take};
