// The pointer's shapes, by CSS's names. Windows has none for the last four, which get
// the nearest it has.
#include "win.h"

#include <string.h>

static const struct {
  const char *name;
  const wchar_t *cursor;
} names[] = {
    {"default", IDC_ARROW},       {"pointer", IDC_HAND},          {"text", IDC_IBEAM},
    {"crosshair", IDC_CROSS},     {"ew-resize", IDC_SIZEWE},      {"ns-resize", IDC_SIZENS},
    {"nwse-resize", IDC_SIZENWSE}, {"nesw-resize", IDC_SIZENESW}, {"not-allowed", IDC_NO},
    {"grab", IDC_HAND},           {"grabbing", IDC_SIZEALL},       {"copy", IDC_ARROW},
    {"context-menu", IDC_ARROW},
};

HCURSOR vui_cursor_of(const char *name) {
  unsigned i = sizeof names / sizeof *names - 1;
  while (i && strcmp(name, names[i].name)) i--;
  return LoadCursorW(NULL, names[i].cursor);
}
void vui_cursor(vui_window *w) {
  if (vui_win_of(w)->inside && !w->locked) SetCursor(vui_cursor_of(w->cursor));
}
