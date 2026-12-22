// The macOS layer's own declarations. Compiled without ARC: every alloc has its release.
#ifndef VUI_MAC_H
#define VUI_MAC_H

#import <Cocoa/Cocoa.h>
#import <QuartzCore/QuartzCore.h>
#include "../vui.h"

@interface VuiWindowDelegate : NSObject <NSWindowDelegate> {
 @public
  vui_window *w;
}
@end

// The content view: draws through its CAMetalLayer (window.m) and takes input, text through the input
// method (text.m).
@interface VuiView : NSView {
 @public
  vui_window *w;
  NSTrackingArea *tracking;
  // The left button's press, while it is down.
  NSEvent *press;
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
  // Its place as last told to the program.
  double x, y;
  // Full screen: is it, should it be, is it on its way; `hide`: off the screen once it is out.
  int full, want_full, changing, hide;
  // Tests: a see-through window that never activates the app, and what it was asked.
  int ghost, dragged, changes;
};

// Runs a turn now, from inside an OS callback (a live resize must draw before it returns).
// Does nothing while a turn runs: what it queued is read by that turn or the next.
void vui_turn_now(void);
vui_event vui_event_of(vui_window *w, int32_t kind);
// place.m: the window's frame may have changed; full screen begins or ends; what is left to do of it.
void vui_moved(vui_window *w);
void vui_full_screen_starts(vui_window *w, int on);
void vui_full_screen_ends(vui_window *w, int on);
void vui_settle(vui_window *w);
int32_t vui_mods(NSEventModifierFlags flags);
int32_t vui_key_of(unsigned short code);

#endif
