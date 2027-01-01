// The one window of an app on a phone, as native/common knows window systems. iOS and Android give it from `vui_os_system`, and put in
// before that what they have: the clipboard, the dialog in which files are chosen. host.c; it also has `vui_wake` and `vui_stop`.
#ifndef VUI_PHONE_WINDOWS_H
#define VUI_PHONE_WINDOWS_H

#include "../common/common.h"

extern vui_system vui_phone_windows;

#endif
