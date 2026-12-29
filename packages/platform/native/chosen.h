// What the user chose in the system's dialog, told to the program; chosen.c, on every OS.
#ifndef VUI_CHOSEN_H
#define VUI_CHOSEN_H

#include "vui.h"

// Queues the VUI_CHOSEN. `paths`: `count` of them, in UTF-8, copied, only for VUI_CHOSEN_PATHS. One that can't be told is left
// out; when none is left it is a VUI_CHOSEN_CANNOT.
void vui_push_chosen(vui_window *w, int32_t chosen, const char *const *paths, int64_t count);
// The same for `vui_test_choose`.
void vui_push_chosen_marked(vui_window *w, int32_t chosen, const char *marked);

#endif
