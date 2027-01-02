// Which system the program was built for; built_for.c, on every OS.
#ifndef VUI_BUILT_FOR_H
#define VUI_BUILT_FOR_H

#include <stdint.h>

// Each OS's: its own VUI_FOR_… of vui.h, always the same.
int32_t vui_os_built_for(void);

#endif
