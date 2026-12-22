// The macOS layer's own declarations. Compiled without ARC: every alloc has its release.
#ifndef VUI_MAC_H
#define VUI_MAC_H

#import <Cocoa/Cocoa.h>
#import <QuartzCore/QuartzCore.h>
#include "../vui.h"

// The content view: draws through its CAMetalLayer (window.m) and takes input, text through the input
// method (text.m).
@interface VuiView : NSView {
 @public
  vui_window *w;
  NSTrackingArea *tracking;
  // Text input is on (`vui_window_set_text_input`); all below is meant only then.
  BOOL input;
  NSRect caret;
  // The program's text around the caret as far as known (nil: not at all), its place in the whole
  // of it, and the selection, counted in the whole.
  NSString *context;
  NSUInteger start;
  NSRange selection;
  // What is being composed, in the selection's place (nil: nothing), and the selection in it.
  NSString *marked;
  NSRange marked_selection;
  // During a key: the events it made so far, and whether the input method gave the key back.
  NSMutableData *held;
  BOOL given_back;
  // By key code: the key went down for the input method, so its release is not the program's.
  BOOL taken[256];
  // Tests: in place of the view's own input context.
  NSTextInputContext *stand_in;
}
- (void)key:(NSEvent *)e action:(int)action;
@end

@interface VuiView (Text) <NSTextInputClient>
@end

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
