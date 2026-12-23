// The pointer's shapes, by CSS's names. Windows has none for grab, grabbing, copy and context-menu.
#include "win.h"

#include <string.h>

static const struct {
  const char *name;
  const wchar_t *cursor;
} names[] = {
    {"default", IDC_ARROW},       {"pointer", IDC_HAND},          {"text", IDC_IBEAM},
    {"crosshair", IDC_CROSS},     {"ew-resize", IDC_SIZEWE},      {"ns-resize", IDC_SIZENS},
    {"nwse-resize", IDC_SIZENWSE}, {"nesw-resize", IDC_SIZENESW}, {"not-allowed", IDC_NO},
};

static unsigned at(const char *name) {
  for (unsigned i = 0; i < sizeof names / sizeof *names; i++) {
    if (!strcmp(name, names[i].name)) return i;
  }
  return 0;
}

HCURSOR vui_cursor_of(const char *name) { return LoadCursorW(NULL, names[at(name)].cursor); }

void vui_window_set_cursor(vui_window *w, const char *name) {
  w->cursor = names[at(name)].name;
  if (w->inside && !w->locked) {
    SetCursor(vui_cursor_of(name));
  }
}
const char *vui_test_cursor(vui_window *w) { return w->cursor; }
