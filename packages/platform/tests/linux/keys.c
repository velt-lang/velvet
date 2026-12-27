// platform (internal): what native/linux/keys.c says is printed on a key, with keyboards of other countries: a layout comes as
// a compositor sends it, so this is wayland.c's way too. No compositor and no window: linux.test.velt builds and runs it.
#define _GNU_SOURCE
#include "../../native/linux/wayland.c"

#include <dlfcn.h>

#include "../../native/linux/x11.h"
#include "server.h"

static vui_window w;

// The keyboard of that country, as a compositor tells of it. Its lists are the system's (xkeyboard-config).
static int country(const char *layout, const char *variant) {
  void *lib = dlopen("libxkbcommon.so.0", RTLD_NOW);
  __typeof__(xkb_keymap_new_from_names) *by_name = (__typeof__(by_name))dlsym(lib, "xkb_keymap_new_from_names");
  __typeof__(xkb_keymap_get_as_string) *written = (__typeof__(written))dlsym(lib, "xkb_keymap_get_as_string");
  if (!xkb) xkb = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
  struct xkb_keymap *map = by_name(xkb, &(struct xkb_rule_names){.layout = layout, .variant = variant}, 0);
  if (!map) return 0;
  char *text = written(map, XKB_KEYMAP_FORMAT_TEXT_V1);
  xkb_keymap_unref(map);
  int file = memfd_create("layout", 0);
  size_t size = strlen(text) + 1;
  HOLDS(write(file, text, size) == (ssize_t)size);
  free(text);
  keyboard_keymap(NULL, NULL, WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1, file, (uint32_t)size);
  return keymap != NULL;
}

// Presses and lets go the key at that place of a US keyboard, with X's modifiers `held`: "<alone> <with Shift> <mods>".
static const char *pressed(int32_t key, uint32_t held) {
  static char said[64];
  said[0] = 0;
  keyboard_modifiers(NULL, NULL, 0, held, 0, 0, 0);
  for (int on = 1; on >= 0; on--) tell_key((uint32_t)vui_code_of(key), on);
  for (vui_event e; (e = vui_next_event()).kind;) {
    char alone[8], shifted[8];
    if (e.kind != VUI_KEY || !e.b) continue;
    vui_utf8((uint32_t)e.x, alone);
    vui_utf8((uint32_t)e.y, shifted);
    snprintf(said, sizeof said, "%s %s %d", alone, shifted, e.c & 15);
  }
  return said;
}
#define PRESS(key, held, what) (strcmp(pressed(key, held), what) ? (void)(wrong = 1, printf("line %d: %s, not %s\n", __LINE__, pressed(key, held), what)) : (void)0)

int main(void) {
  enum { SHIFT = 1, LOCK = 2, CONTROL = 4, ALT = 8, ALTGR = 128 };
  if (!vui_load_xkb()) return 77;
  w.number = 1;
  w.next = vui_windows;
  vui_windows = typing = &w;
  if (!country("de", "")) return 77;
  PRESS('Y', CONTROL, "z Z 2");
  PRESS('Y', CONTROL | SHIFT, "z Z 3"); // what is held doesn't matter
  PRESS('Y', LOCK, "z Z 0");
  PRESS('7', 0, "7 / 0");
  PRESS(']', 0, "+ * 0");
  PRESS('`', 0, "^ \u00B0 0"); // a dead key
  PRESS(';', 0, "\u00F6 \u00D6 0");
  PRESS('Q', ALTGR, "@ @ 0");
  PRESS('7', ALTGR, "{ { 0");
  PRESS('Q', 0, "q Q 0"); // and it is over with AltGr
  PRESS(290, 0, "  0"); // F1
  PRESS(257, 0, "  0"); // Enter
  PRESS(32, CONTROL, "  2");
  HOLDS(country("fr", ""));
  PRESS('Q', CONTROL, "a A 2");
  PRESS('1', 0, "& 1 0");
  PRESS('M', 0, ", ? 0");
  HOLDS(country("ru", ""));
  PRESS('C', CONTROL, "\u0441 \u0421 2");
  PRESS('/', 0, ". , 0");
  PRESS('C', ALTGR, "\u0441 \u0421 0"); // nothing there
  HOLDS(country("us", "intl"));
  PRESS('\'', 0, "' \" 0");
  HOLDS(country("pl", ""));
  PRESS('E', ALTGR, "\u0119 \u0119 0");
  PRESS('E', ALT, "e E 4");
  return wrong;
}
