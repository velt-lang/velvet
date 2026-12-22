// The macOS layer's own declarations. Compiled without ARC: every alloc has its release.
#ifndef VUI_MAC_H
#define VUI_MAC_H

#import <Cocoa/Cocoa.h>
#import <QuartzCore/QuartzCore.h>
#include "../vui.h"

@class VuiView;

struct vui_window {
  NSWindow *window;
  VuiView *view;
  id delegate;
  CADisplayLink *link;
  int resizing;
};

// Runs a turn now, from inside an OS callback (a live resize must draw before it returns).
// Does nothing while a turn runs: what it queued is read by that turn or the next.
void vui_turn_now(void);
vui_event vui_event_of(vui_window *w, int32_t kind);
int32_t vui_mods(NSEventModifierFlags flags);
int32_t vui_key_of(unsigned short code);

#endif
