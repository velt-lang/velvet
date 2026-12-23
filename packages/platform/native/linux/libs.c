// The libraries of libs.h, opened.
#define VUI_LIBS_OWN
#include "libs.h"

#include <dlfcn.h>
#include <stddef.h>

#define DEFINE(name) __typeof__(name) *vui_##name;
WAYLAND_FUNCTIONS(DEFINE)
CURSOR_FUNCTIONS(DEFINE)
XKB_FUNCTIONS(DEFINE)

#define FIND(name) ok = ok && (*(void **)&vui_##name = dlsym(lib, #name)) != NULL;

int vui_load_xkb(void) {
  if (vui_xkb_keysym_to_utf32) return 1;
  void *lib = dlopen("libxkbcommon.so.0", RTLD_NOW | RTLD_LOCAL);
  int ok = lib != NULL;
  XKB_FUNCTIONS(FIND)
  return ok;
}
int vui_load_wayland(void) {
  void *lib = dlopen("libwayland-client.so.0", RTLD_NOW | RTLD_LOCAL);
  int ok = lib != NULL;
  WAYLAND_FUNCTIONS(FIND)
  lib = dlopen("libwayland-cursor.so.0", RTLD_NOW | RTLD_LOCAL);
  ok = ok && lib != NULL;
  CURSOR_FUNCTIONS(FIND)
  return ok && vui_load_xkb();
}
