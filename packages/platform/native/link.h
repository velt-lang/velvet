// A link that goes out of the app; link.c, on every OS.
#ifndef VUI_LINK_H
#define VUI_LINK_H

#include <stdint.h>

// The system's: hands the address to what the user has for it, and doesn't wait. Never through a shell. 0: the system said at once that it can't.
int32_t vui_link_out(const char *url);
// While windows are ghosts links are only noted: told by whoever switches them. What was noted before is forgotten.
void vui_links_noted(int32_t on);

#endif
