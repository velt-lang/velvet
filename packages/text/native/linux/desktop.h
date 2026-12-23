// desktop.c: what the user chose for their desktop.
#ifndef VTEXT_LINUX_DESKTOP_H
#define VTEXT_LINUX_DESKTOP_H

#include <stdbool.h>
#include <stddef.h>

enum { VT_FAMILY = 256 }; // room for a family's name
// The name of the user's font, a family's with perhaps a style after it; "" when the desktop doesn't say.
const char *vt_desktop_font(void);
// That name in what a desktop writes for a font, with its size and more.
void vt_family_in(const char *said, char *into, size_t room);
// Takes a word for a style off the end; false when there is none. "Arial Black" is a family, "Inter Bold" is not: only who
// knows the fonts can say, so the whole name is tried first.
bool vt_less_style(char *family);

#endif
