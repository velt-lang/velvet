// desktop.c: what the user chose for their desktop.
#ifndef VTEXT_LINUX_DESKTOP_H
#define VTEXT_LINUX_DESKTOP_H

#include <stdbool.h>
#include <stddef.h>

// The family of the user's font; "" when the desktop doesn't say.
const char *vt_desktop_font(void);
// The family in what a desktop writes for a font.
void vt_family_in(const char *said, char *into, size_t room);

#endif
