// The one window of an app on a phone, as native/common knows window systems. iOS and Android give it from `vui_os_system`, and put in
// before that what they have: the clipboard, the dialog in which files are chosen. host.c; it also has `vui_wake` and `vui_stop`.
#ifndef VUI_PHONE_WINDOWS_H
#define VUI_PHONE_WINDOWS_H

#include "../common/common.h"

extern vui_system vui_phone_windows;

// The program behind it: library.c's, or the system's own file where the app is an ordinary program. Each once: with `vui_host_begin`, and
// once the app is over, by the system's word or its own. The second isn't told where the process ends without a word.
void vui_program_begin(void);
void vui_program_end(void);
// What it says at the end of a turn: in so many seconds one of its tasks is due; below 0: none is.
void vui_program_due(double seconds);

#endif
