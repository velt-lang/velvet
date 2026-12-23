// A window's handle on Linux, as the platform package's `vui_window_surface` gives it
// (packages/platform/native/linux/linux.h has the same): two window systems, and both need two things.
#ifndef VGPU_LINUX_HANDLE_H
#define VGPU_LINUX_HANDLE_H

#include <stdint.h>

enum { HANDLE_NONE = 0, HANDLE_WAYLAND = 1, HANDLE_X11 = 2 };

typedef struct {
  int32_t kind;
  void *display;   // wl_display, or Xlib's Display
  void *surface;   // wl_surface
  uint64_t window; // X11's
  int32_t shown;   // it is on the screen, so it may be drawn
} linux_handle;

#endif
