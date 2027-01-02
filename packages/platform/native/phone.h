// What a phone tells of an app and its windows, as a system reports it; phone.c, on every OS. All on the first thread; none of
// them makes a turn by itself. A desktop tells nothing of this: there only tests do, and the phone that a window plays.
#ifndef VUI_PHONE_H
#define VUI_PHONE_H

#include "vui.h"

// Each is as its event in vui.h says. What the program knows already isn't told again.
void vui_told_paused(vui_window *w, int32_t on); // its fingers are cancelled too
void vui_told_memory(vui_window *w);
void vui_told_covered(vui_window *w, const double all[5], double seconds);
int32_t vui_told_back(vui_window *w, int32_t what, double how_far, int32_t edge); // 0: `w` doesn't take it
// `w` NULL: no window is there yet, and the address is kept for `vui_told_links`, which gives `w` all that are.
void vui_told_link(vui_window *w, const char *url);
void vui_told_links(vui_window *w);
// `vui_app_variant` is `name` from now on: once, before the program begins; what comes after the first is let go. What is no name
// (`vui_is_variant_name`) is none, and `vui_app_variant_wrong` says so.
void vui_told_variant(const char *name);
// `vui_app_allows` is `names` from now on: once, before the program begins; what comes after the first is let go, and one that is too long too.
void vui_told_allows(const char *names);
// The program begins, and there is a view that would have said it: no list means nothing, and all for who works on the app (`vui_app_allows`).
void vui_told_no_allows(void);
// One types on the screen here (`vui_types_on_screen`): a phone's host says so as it begins.
void vui_told_types_on_screen(int32_t on);

// Who is told when the app's own code failed (`vui_failed`): the host of a phone, once as it begins, and at once of a failure from before
// it began. None: nobody, as on a desktop.
void vui_fails_by(void (*tell)(const char *message));

int vui_is_paused(const vui_window *w);
// Whether `w` takes "back", and the field that is typed into: a VUI_KIND_…, `flags` its VUI_FIELD_…
int32_t vui_takes_back(const vui_window *w);
int32_t vui_text_kind(const vui_window *w, int32_t *flags);
int32_t vui_asked_keyboard(vui_window *w); // `vui_window_ask_keyboard` was called since the last time
void vui_phone_forget(vui_window *w); // the window is gone

// Each OS's: `vui_is_paused` of `w` is another now.
void vui_os_paused(vui_window *w);

#endif
