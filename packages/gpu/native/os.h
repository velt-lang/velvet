// What wgpu.c needs of the OS (native/<os>), so that it never asks which one it is on.
#ifndef VGPU_OS_H
#define VGPU_OS_H

#include <stddef.h>
#include <stdint.h>

#include "functions.h"

// Loads a library by its path, in UTF-8. NULL: it can't,
// and `vgpu_os_why` says why, until the next call of either.
void *vgpu_os_open(const char *path);
void *vgpu_os_find(void *library, const char *name); // NULL: it has no such function
const char *vgpu_os_why(void);
// The graphics APIs that wgpu may use here.
WGPUInstanceBackend vgpu_os_backends(void);
// A surface for a window's handle (the platform package's `vui_window_surface`); NULL: that is no window here.
WGPUSurface vgpu_os_surface(const vgpu_functions *w, WGPUInstance instance, void *handle);
// A phone's window, where a surface comes and goes while the handle stays: the struct that the platform package's
// `vui_window_surface` gives there (host.h has it as vui_phone_surface). NULL: no such handle, as on every desktop. What else
// is asked here of a phone's window gets its `surface` in place of the handle, and only while there is one.
typedef struct {
  void *surface;           // that there is now; NULL: none
  int32_t number;          // another with each
  void (*going)(void *of); // set here, called before it goes: it comes back when the GPU has nothing more to do with it
  void *of;
} vgpu_phone;
vgpu_phone *vgpu_os_phone(void *handle);
// The mode in which this system shows premultiplied colours over what is behind a window. Whether a window has it is asked
// of its surface: wgpu ends the process for a mode that it hasn't got.
WGPUCompositeAlphaMode vgpu_os_clear(void);
// The pixels that every window here can show, a VGPU_FORMAT_...: known before there is a window, as pipelines are made before.
int32_t vgpu_os_window_format(void);
// Whether the window is where it can be drawn to now; 0: a frame of it is none, and nothing is asked of wgpu.
int32_t vgpu_os_visible(void *handle);
// Whether a window can have one surface only: after a lost device the old one is let go of before the new is made.
// Where it needn't be it is kept: a surface that has a lost device's frame can end the process as it goes.
int32_t vgpu_os_one_surface(void);
// Whether a window whose surface must stay, as a lost device's frame is in it, can have another one all the same. `driver`:
// the GPU's, by its own name; "": not known. (Where it can't, wgpu ends the process.)
int32_t vgpu_os_second_surface(const char *driver);
// Whether a surface of this window can be sized now; 0: no, and the reason in `why`. (wgpu ends the process.)
int32_t vgpu_os_presentable(void *handle, char *why, size_t size);
// From now on the GPU of this name is the one that is looked at; NULL: none, and nothing of it is kept.
void vgpu_os_watch(const char *adapter);
// Whether the system took that GPU's device away, and why, where it can be asked: wgpu ends the process for what is
// submitted after that. Where it says no, the loss is known by the first call that fails.
int32_t vgpu_os_removed(char *why, size_t size);
// Waits about 0.1 ms, never much less: how often a wait looks is what its patience is counted in.
void vgpu_os_nap(void);
// Before wgpu sizes a window's surface: one of `vgpu_test_layer`'s gets that size where it matters, as nobody else gives it
// one. A real window has its size already.
void vgpu_os_sizing(void *handle, int32_t width, int32_t height);
// After wgpu has sized it: what wgpu leaves in a way we don't want.
void vgpu_os_configured(void *handle);
// The bytes of GPU memory the process holds; 0: the OS doesn't say. `metal`: the device's, NULL where it isn't Metal's.
int64_t vgpu_os_memory(void *metal);

#endif
