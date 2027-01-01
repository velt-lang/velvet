// Fingers on a touch screen, as a system tells of them; touch.c, on every OS.
#ifndef VUI_TOUCH_H
#define VUI_TOUCH_H

#include "vui.h"

// `id`: the system's own for the finger while it is down. `what`: a VUI_TOUCH_…. A finger that isn't known, as its
// beginning wasn't told or it was cancelled since, is nobody's; so is one that ends, whatever `w` is then.
void vui_told_touch(vui_window *w, int64_t id, int32_t what, double x, double y, double width, int32_t mods);
// The same, and when it was, as `vui_now`: for a system that tells of it later, or of several places at once.
void vui_told_touch_at(vui_window *w, int64_t id, int32_t what, double x, double y, double width, int32_t mods, double time);
void vui_touch_cancel(vui_window *w); // all of the window's fingers are the system's now; NULL: every window's
void vui_touch_forget(vui_window *w); // the window is gone, and nobody is told
int vui_touching(const vui_window *w); // a finger is down in it
// Each OS's: no sheet covers the window, its space is shown and no menu is open. A finger begins only then.
int vui_has_input(const vui_window *w);

#endif
