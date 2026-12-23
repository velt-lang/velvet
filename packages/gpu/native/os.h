// What wgpu.c needs of the OS (native/<os>), so that it never asks which one it is on.
#ifndef VGPU_OS_H
#define VGPU_OS_H

#include <stdint.h>

#include "functions.h"

// Where wgpu-native is looked for when no path is given: beside the program, or in its bundle. NULL ends them.
extern const char *const vgpu_os_libraries[];
// A surface for a window's handle (the platform package's `vui_window_surface`); NULL: that is no window here.
WGPUSurface vgpu_os_surface(const vgpu_functions *w, WGPUInstance instance, void *handle);
// After wgpu has sized it: what wgpu leaves in a way we don't want.
void vgpu_os_configured(void *handle);
// The bytes of GPU memory the process holds; 0: the OS doesn't say. `metal`: the device's, NULL elsewhere.
int64_t vgpu_os_memory(void *metal);

#endif
