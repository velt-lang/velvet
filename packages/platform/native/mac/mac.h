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
  // That press was the right button's by its Control key, so its release is too.
  BOOL secondary;
  // How large the pinch under way made things, all in all.
  double pinched;
  // The pointer's shape over the content; nil: the arrow.
  NSCursor *cursor;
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
  // Files are over it, as the program was told, and where (drop.m).
  BOOL dropping;
  NSPoint drop;
  // Tests: in place of the view's own input context.
  NSTextInputContext *stand_in;
}
- (void)key:(NSEvent *)e action:(int)action;
@end

@interface VuiView (Text) <NSTextInputClient>
- (void)edit:(int32_t)what into:(NSMutableData *)events;
// The caret as a system's own input puts it: `from` and `to` in the program's text, `to` where the caret is drawn.
- (void)selectFrom:(int64_t)from to:(int64_t)to;
@end

@interface VuiView (Edits) <NSMenuItemValidation>
@end

enum { VUI_BUTTONS = 32 };
struct vui_window {
  NSWindow *window;
  VuiView *view;
  id delegate;
  CADisplayLink *link;
  double asked_at;  // when a frame was asked for (CACurrentMediaTime); see `watch`
  int watched;
  int unseen; // its last frame came while macOS showed it to nobody: there was nothing to draw to
  int resizing;
  // Down, as the program was told: keys by the OS's code, mouse buttons by number (input.m).
  uint8_t keys[256], buttons[VUI_BUTTONS];
  // The pointer is locked; where it goes back to; its next movement is the warp's.
  int locked, warped;
  // The OS gives it the keyboard; a sheet covers it; its space isn't shown; and all in all: the program
  // was told that it has the keyboard.
  int key, covered, away, focused;
  CGPoint pointer;
  // Its place as last told to the program.
  double x, y;
  // Full screen: is it, should it be, is it on its way; `hide`: off the screen once it is out.
  int full, want_full, changing, hide;
  // Maximised, AppKit's "zoomed": as the program was told, should it be, is it on its way, and where to.
  int maximised, want_max, zooming;
  NSRect goal;
  id choice; // choose.m: the dialog that it has open; nil: none
  int flags; // VUI_WINDOW_…, as they hold
  // `vui_window_set_solid`: parts of x, y, width, height; `solids` below 0: all of it.
  double *solid;
  int32_t solids;
  struct vui_heard *heard; // heard.m: what a screen reader hears of it
  // Tests: it is a ghost, and how often it was dragged, sent to full screen or back, and asked to take
  // the keyboard; it plays being in a space that isn't shown.
  int ghost, dragged, changes, asked, elsewhere;
};

// Whether the window takes a press there (`vui_window_set_solid`).
int vui_solid_at(vui_window *w, double x, double y);
// `text`, UTF-8, as it is; empty when it isn't UTF-8. Autoreleased.
NSString *vui_string(const char *text);
// `s` as UTF-8 from malloc, which the queue frees. A lone surrogate becomes a question mark.
char *vui_copy_of(NSString *s);
// edit.m: what a command means for an editor, one VUI_EDIT_… or two; gives how many. The ghosts'
// clipboard in place of the user's.
int32_t vui_edits_of(SEL selector, int32_t edits[2]);
// The item in `menu`, or in one in it, that is for an editor and whose shortcut `e` is; nil: none.
NSMenuItem *vui_edit_item(NSMenu *menu, NSEvent *e);
void vui_play_clipboard(int on);
// Runs a turn now, from inside an OS callback (a live resize must draw before it returns).
// Does nothing while a turn runs: what it queued is read by that turn or the next.
void vui_turn_now(void);
// What a window is made of: NSWindow, or the tests' ghost of it.
Class vui_window_class(void);
vui_event vui_event_of(vui_window *w, int32_t kind);
// cursor.m: the OS's cursor for CSS's name.
NSCursor *vui_cursor_of(const char *name);
// place.m: the window's frame may have changed; full screen begins or ends; what is left to do of it.
void vui_moved(vui_window *w);
// Whether its size and place are its own: what it goes back to. Whether it is maximised is looked at anew: AppKit gives no
// notice of it. `ended`: a zoom or a live resize is over.
int32_t vui_own(vui_window *w);
void vui_look_zoomed(vui_window *w, int ended);
void vui_push_size(vui_window *w);
NSWindowStyleMask vui_style_of(int32_t title_bar);
// The height that AppKit's places are counted up from: the main display's.
double vui_main_height(void);
// test.m: the screens that ghosts play being on; -1: there are no ghosts.
int32_t vui_played_screens(vui_screen *all, int32_t most);
void vui_full_screen_starts(vui_window *w, int on);
void vui_full_screen_ends(vui_window *w, int on);
void vui_settle(vui_window *w);
// input.m: the window that has the keyboard, or NULL; whether `w` has it may have changed; it closes.
vui_window *vui_keyed(void);
void vui_keyboard(vui_window *w);
void vui_input_closed(vui_window *w);
// Lets go of the buttons told down, all but those of `still` (a bit each).
void vui_buttons_up(vui_window *w, NSUInteger still);
void vui_mouse_delta(vui_window *w, NSEvent *e);
void vui_watch_releases(void);
// Menus and spaces, which take the input without a word to the window; `vui_no_menu`: a new app begins.
void vui_watch_interruptions(void);
void vui_look_again(void);
void vui_no_menu(void);
// heard.m: an app begins; a window is made, whose view may be asked as soon as it has it; it is there; it goes, and its view has no
// window any more.
void vui_heard_begin(void);
void vui_heard_made(vui_window *w);
void vui_heard_opened(vui_window *w);
void vui_heard_closed(vui_window *w);
// What the user wants of all programs (wishes.m), as it is when an app begins.
void vui_wishes_begin(void);
// The one pointer there is; test.m puts its own in its place while windows are ghosts. (And NSCursor's
// hide and unhide.)
typedef struct {
  CGPoint (*where)(void);
  CGError (*warp)(CGPoint to);
  CGError (*associate)(boolean_t with_mouse);
} vui_pointer;
extern vui_pointer vui_the_pointer;
extern const vui_pointer vui_real_pointer;
// choose.m: the window closes, and its dialog with it.
void vui_choose_closed(vui_window *w);
// pads.m: tells a new window which are connected; tells the window with the keyboard what changed, or
// that everything is let go; the app's end.
void vui_pads_greet(vui_window *w);
void vui_pads_tell(void);
void vui_pads_silent(void);
void vui_pads_stop(void);
int32_t vui_mods(NSEventModifierFlags flags);
int32_t vui_key_of(unsigned short code);
unsigned short vui_code_of(int32_t key); // the first that gives it; 0xFFFF: none
// prints.m: what the user's layout has on a key, alone and with Shift, as a VUI_KEY tells it; and what another one has.
void vui_key_prints(unsigned short code, uint32_t prints[2]);
void vui_layout_prints(const void *layout, unsigned short code, uint32_t prints[2]);

#endif
