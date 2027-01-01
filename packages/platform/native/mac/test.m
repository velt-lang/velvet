// Tests: input as the OS gives it, and a stand-in for the input method. Nothing here reaches other
// apps, and nothing outside tests calls it.
#import "mac.h"
#include "../link.h"
#import <objc/runtime.h>

// The keys of a pair, left and right, and the flag's bit that is each one's own (IOLLEvent.h).
static const struct {
  int32_t key[2];
  NSUInteger bit[2];
  int32_t mod;
} pairs[] = {{{56, 60}, {0x2, 0x4}, 1},
             {{59, 62}, {0x1, 0x2000}, 2},
             {{58, 61}, {0x20, 0x40}, 4},
             {{55, 54}, {0x8, 0x10}, 8}};
// What of them the tests hold down, in whichever window.
static int down_now[4][2];

static NSEventModifierFlags flags_of(int32_t mods) {
  return ((mods & 1) ? NSEventModifierFlagShift : 0) | ((mods & 2) ? NSEventModifierFlagControl : 0) |
         ((mods & 4) ? NSEventModifierFlagOption : 0) | ((mods & 8) ? NSEventModifierFlagCommand : 0);
}

// What NSApplication does with a shortcut before the window hears of a key: it asks the views, then the menus. No
// ghost has the keyboard, so this does it for the ghost's view.
static BOOL taken(NSEvent *e, VuiView *v) {
  if ([v performKeyEquivalent:e]) {
    return YES;
  }
  NSMenuItem *item = vui_edit_item(NSApp.mainMenu, e);
  if (item && [v validateMenuItem:item]) {
    [v tryToPerform:item.action with:item];
  }
  return item != nil;
}

void vui_test_key(vui_window *w, int32_t key, const char *text, int32_t down, int32_t mods) {
  @autoreleasepool {
    NSString *s = [NSString stringWithUTF8String:text] ?: @"";
    if (!s.length && key >= 290 && key <= 301) {
      // F1 to F12 come with a character of the Mac's own. Without it the text input says nothing of the key while a field
      // has the focus, and the view takes it for the input method's.
      s = [NSString stringWithFormat:@"%C", (unichar)(NSF1FunctionKey + (key - 290))];
    }
    NSEvent *e = [NSEvent keyEventWithType:down ? NSEventTypeKeyDown : NSEventTypeKeyUp
                                  location:NSZeroPoint
                             modifierFlags:flags_of(mods)
                                 timestamp:NSProcessInfo.processInfo.systemUptime
                              windowNumber:w->window.windowNumber
                                   context:nil
                                characters:s
               charactersIgnoringModifiers:s
                                 isARepeat:NO
                                   keyCode:vui_code_of(key)];
    if (!down && (mods & 8)) {
      // The way that a release takes, which stops at NSApplication while Command is down.
      [NSApp sendEvent:e];
      return;
    }
    if (down && (mods & 8) && taken(e, w->view)) {
      return;
    }
    // To the window itself: NSApplication drops keys while no window of ours is the key window.
    [w->window sendEvent:e];
  }
}
void vui_test_modifier(vui_window *w, int32_t key, int32_t mods) {
  unsigned short code = vui_code_of(key);
  @autoreleasepool {
    NSUInteger own = 0;
    for (int i = 0; i < 4; i++) {
      for (int k = 0; k < 2; k++) {
        down_now[i][k] = (mods & pairs[i].mod) && down_now[i][k] != (pairs[i].key[k] == code);
        own |= down_now[i][k] ? pairs[i].bit[k] : 0;
      }
    }
    NSEvent *e = [NSEvent keyEventWithType:NSEventTypeFlagsChanged
                                  location:NSZeroPoint
                             modifierFlags:flags_of(mods) | own
                                 timestamp:NSProcessInfo.processInfo.systemUptime
                              windowNumber:w->window.windowNumber
                                   context:nil
                                characters:@""
               charactersIgnoringModifiers:@""
                                 isARepeat:NO
                                   keyCode:code];
    [w->window sendEvent:e];
  }
}

void vui_test_mouse(vui_window *w, int32_t button, int32_t down, double x, double y) {
  vui_test_click(w, button, down, x, y, 0, 1);
}

void vui_test_click(vui_window *w, int32_t button, int32_t down, double x, double y, int32_t mods,
                    int32_t clicks) {
  @autoreleasepool {
    if (button > 1) {
      // Made and handed to the view, never posted.
      CGEventRef c = CGEventCreateMouseEvent(
          NULL, down ? kCGEventOtherMouseDown : kCGEventOtherMouseUp, CGPointZero, 0);
      CGEventSetIntegerValueField(c, kCGMouseEventButtonNumber, button);
      NSEvent *e = [NSEvent eventWithCGEvent:c];
      down ? [w->view otherMouseDown:e] : [w->view otherMouseUp:e];
      CFRelease(c);
      return;
    }
    NSEventType type = button == 1 ? (down ? NSEventTypeRightMouseDown : NSEventTypeRightMouseUp)
                                   : (down ? NSEventTypeLeftMouseDown : NSEventTypeLeftMouseUp);
    NSPoint p = [w->view convertPoint:NSMakePoint(x, y) toView:nil];
    NSEvent *e = [NSEvent mouseEventWithType:type
                                    location:p
                               modifierFlags:flags_of(mods)
                                   timestamp:NSProcessInfo.processInfo.systemUptime
                                windowNumber:w->window.windowNumber
                                     context:nil
                                 eventNumber:0
                                  clickCount:clicks
                                    pressure:down ? 1 : 0];
    // To the view itself: a window off the screen finds no view under the pointer.
    if (button == 1) {
      down ? [w->view rightMouseDown:e] : [w->view rightMouseUp:e];
    } else {
      down ? [w->view mouseDown:e] : [w->view mouseUp:e];
    }
  }
}

void vui_test_scroll(vui_window *w, double x, double y, double dx, double dy, int32_t phase) {
  @autoreleasepool {
    // Made, not posted: nobody but this view gets it.
    BOOL wheel = phase == VUI_PHASE_NONE;
    CGEventRef made = CGEventCreateScrollWheelEvent2(
        NULL, wheel ? kCGScrollEventUnitLine : kCGScrollEventUnitPixel, 2, (int32_t)dy, (int32_t)dx, 0);
    static const int64_t phases[] = {0, 128, 1, 2, 4, 0, 0}, glides[] = {0, 0, 0, 0, 0, 2, 3};
    CGEventSetIntegerValueField(made, kCGScrollWheelEventScrollPhase, phases[phase]);
    CGEventSetIntegerValueField(made, kCGScrollWheelEventMomentumPhase, glides[phase]);
    NSPoint p = [w->window convertPointToScreen:[w->view convertPoint:NSMakePoint(x, y) toView:nil]];
    CGEventSetLocation(made, CGPointMake(p.x, NSMaxY(NSScreen.screens.firstObject.frame) - p.y));
    [w->view scrollWheel:[NSEvent eventWithCGEvent:made]];
    CFRelease(made);
  }
}

// AppKit makes such events itself and lets nobody else: this one says what a trackpad's would.
@interface VuiTestPinch : NSEvent {
 @public
  NSPoint at;
  double by;
  NSEventPhase part;
  NSEventModifierFlags held;
}
@end
@implementation VuiTestPinch
- (NSEventType)type { return NSEventTypeMagnify; }
- (NSPoint)locationInWindow { return at; }
- (CGFloat)magnification { return by; }
- (NSEventPhase)phase { return part; }
- (NSEventModifierFlags)modifierFlags { return held; }
- (NSTimeInterval)timestamp { return NSProcessInfo.processInfo.systemUptime; }
@end

void vui_test_pinch(vui_window *w, double x, double y, double by, int32_t phase, int32_t mods) {
  @autoreleasepool {
    VuiTestPinch *e = [[[VuiTestPinch alloc] init] autorelease];
    e->at = [w->view convertPoint:NSMakePoint(x, y) toView:nil];
    e->by = by;
    e->part = phase == VUI_PHASE_BEGIN ? NSEventPhaseBegan
              : phase == VUI_PHASE_END ? NSEventPhaseEnded
              : phase == VUI_PHASE_STOP ? NSEventPhaseCancelled
                                       : NSEventPhaseChanged;
    e->held = flags_of(mods);
    [w->view magnifyWithEvent:e];
  }
}

void vui_test_mouse_move(vui_window *w, double x, double y) {
  @autoreleasepool {
    NSEvent *e = [NSEvent mouseEventWithType:NSEventTypeMouseMoved
                                    location:[w->view convertPoint:NSMakePoint(x, y) toView:nil]
                               modifierFlags:0
                                   timestamp:NSProcessInfo.processInfo.systemUptime
                                windowNumber:w->window.windowNumber
                                     context:nil
                                 eventNumber:0
                                  clickCount:0
                                    pressure:0];
    [w->view mouseMoved:e];
  }
}

void vui_test_mouse_delta(vui_window *w, double x, double y, double raw_x, double raw_y) {
  @autoreleasepool {
    // Made and handed to the view, never posted: no pointer moves.
    CGEventRef c = CGEventCreateMouseEvent(NULL, kCGEventMouseMoved, CGPointZero, 0);
    CGEventSetDoubleValueField(c, kCGMouseEventDeltaX, x);
    CGEventSetDoubleValueField(c, kCGMouseEventDeltaY, y);
    CGEventSetDoubleValueField(c, kCGEventUnacceleratedPointerMovementX, raw_x);
    CGEventSetDoubleValueField(c, kCGEventUnacceleratedPointerMovementY, raw_y);
    [w->view mouseMoved:[NSEvent eventWithCGEvent:c]];
    CFRelease(c);
  }
}

void vui_test_close(vui_window *w) {
  @autoreleasepool {
    [w->window performClose:nil];
  }
}

// (Only the event: the window is still there.)
void vui_test_lose(vui_window *w) {
  vui_event e = vui_event_of(w, VUI_CLOSE);
  e.a = 1;
  vui_push(e);
  vui_wake(NULL);
}

void vui_test_quit(void) {
  @autoreleasepool {
    [NSApp terminate:nil];
  }
}

@interface VuiGhost : NSWindow {
  BOOL away; // in the Dock, as far as the program can tell
  NSRect large, back; // maximised, and what it goes back to
}
@end
// The ghost that plays having the keyboard. AppKit gives it to no window while another app is active.
static NSWindow *ghost_key;
@implementation VuiGhost
- (instancetype)initWithContentRect:(NSRect)r
                          styleMask:(NSWindowStyleMask)style
                            backing:(NSBackingStoreType)backing
                              defer:(BOOL)defer {
  self = [super initWithContentRect:r styleMask:style backing:backing defer:defer];
  self.alphaValue = 0;
  self.ignoresMouseEvents = YES;
  return self;
}
// AppKit gives the keyboard and takes it as the user of the Mac goes from app to app: not here, where
// only the test says who has it.
- (BOOL)canBecomeKeyWindow { return NO; }
- (BOOL)canBecomeMainWindow { return NO; }
- (void)becomeKeyWindow {
}
- (void)resignKeyWindow {
}
// Whatever the user of the Mac does with its spaces meanwhile.
- (BOOL)isOnActiveSpace {
  VuiWindowDelegate *d = (VuiWindowDelegate *)self.delegate;
  return !d || !d->w->elsewhere; // AppKit asks before there is one
}
// Nor whatever lies over it: it is clear, but macOS says that it is covered, and wgpu, which asks here, then gives no picture.
- (NSWindowOcclusionState)occlusionState { return self.visible ? NSWindowOcclusionStateVisible : 0; }
- (void)makeKeyAndOrderFront:(id)sender {
  [self orderFront:sender];
  NSNotification *n = [NSNotification notificationWithName:@"ghost" object:self];
  if (ghost_key != self) {
    [ghost_key.delegate windowDidResignKey:n];
    ghost_key = self;
    [self.delegate windowDidBecomeKey:n];
  }
}
- (BOOL)isMiniaturized { return away; }
// Whether AppKit would bring it back by this alone is not relied on.
- (void)orderFront:(id)sender {
  if (!away) {
    BOOL was = self.visible;
    [super orderFront:sender];
    // Behind another window it is news to nobody but us: see `occlusionState`.
    if (!was) [self.delegate windowDidChangeOcclusionState:[NSNotification notificationWithName:@"ghost" object:self]];
  }
}
- (void)miniaturize:(id)sender {
  away = YES;
  [self orderOut:nil];
  [NSNotificationCenter.defaultCenter postNotificationName:NSWindowDidMiniaturizeNotification object:self];
}
- (void)deminiaturize:(id)sender {
  away = NO;
  [self orderFront:nil];
  [NSNotificationCenter.defaultCenter postNotificationName:NSWindowDidDeminiaturizeNotification object:self];
}
- (void)close {
  if (ghost_key == self) {
    ghost_key = nil;
  }
  [super close];
}
- (void)toggleFullScreen:(id)sender {
  VuiWindowDelegate *d = (VuiWindowDelegate *)self.delegate;
  NSNotification *n = [NSNotification notificationWithName:@"ghost" object:self];
  BOOL on = !d->w->full;
  d->w->changes++;
  on ? [d windowWillEnterFullScreen:n] : [d windowWillExitFullScreen:n];
  // Later, as in AppKit, and nowhere when the window closed by then.
  dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 5 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
    id<NSWindowDelegate> still = self.delegate;
    on ? [still windowDidEnterFullScreen:n] : [still windowDidExitFullScreen:n];
  });
}
// Beyond the user's own screens as well.
- (NSRect)constrainFrameRect:(NSRect)r toScreen:(NSScreen *)screen { return r; }
- (BOOL)isZoomed { return !NSIsEmptyRect(large) && NSEqualRects(self.frame, large); }
- (void)zoom:(id)sender {
  NSRect to = back;
  if (!self.zoomed) {
    vui_screen all[2];
    vui_played_screens(all, 2);
    vui_screen s = all[NSMidX(self.frame) >= all[1].x];
    back = self.frame;
    to = large = NSMakeRect(s.x, vui_main_height() - s.y - s.height, s.width, s.height);
  }
  // In two steps, as AppKit shows the way.
  if ([self.delegate windowShouldZoom:self toFrame:to]) {
    NSRect now = self.frame;
    [self setFrame:NSMakeRect((NSMinX(now) + NSMinX(to)) / 2, (NSMinY(now) + NSMinY(to)) / 2,
                              (NSWidth(now) + NSWidth(to)) / 2, (NSHeight(now) + NSHeight(to)) / 2)
           display:YES];
    [self setFrame:to display:YES];
  }
}
- (void)performWindowDragWithEvent:(NSEvent *)e {
  ((VuiWindowDelegate *)self.delegate)->w->dragged++;
}
@end

// The pointer that ghosts play with: what was done to it, instead of doing it to the real one.
static struct {
  CGPoint at;
  int hidden, parted;
} played;
static CGPoint played_where(void) { return played.at; }
static CGError played_warp(CGPoint to) {
  played.at = to;
  return kCGErrorSuccess;
}
static CGError played_associate(boolean_t with_mouse) {
  played.parted = !with_mouse;
  return kCGErrorSuccess;
}

static int ghosts;
// As those of native/common/ghost.c.
int32_t vui_played_screens(vui_screen *all, int32_t most) {
  static const vui_screen SCREENS[] = {{0, 25, 1440, 875, 1}, {1440, 0, 1920, 1080, 1}};
  for (int32_t i = 0; ghosts && i < 2 && i < most; i++) {
    all[i] = SCREENS[i];
  }
  return ghosts ? 2 : -1;
}
void vui_test_ghosts(int32_t on) {
  // NSCursor's own two methods give way as well: what calls them is the code that is tested.
  static IMP real[2];
  Method hide = class_getClassMethod([NSCursor class], @selector(hide));
  Method unhide = class_getClassMethod([NSCursor class], @selector(unhide));
  if (on && !ghosts) {
    played.at = CGPointMake(7, 9);
    played.hidden = played.parted = 0;
    vui_the_pointer = (vui_pointer){played_where, played_warp, played_associate};
    real[0] = method_setImplementation(hide, imp_implementationWithBlock(^(id c) {
      played.hidden++;
    }));
    real[1] = method_setImplementation(unhide, imp_implementationWithBlock(^(id c) {
      played.hidden--;
    }));
  } else if (!on && ghosts) {
    vui_the_pointer = vui_real_pointer;
    method_setImplementation(hide, real[0]);
    method_setImplementation(unhide, real[1]);
  }
  if (!on != !ghosts) {
    vui_play_clipboard(on);
  }
  ghosts = on;
  vui_links_noted(on);
}

void vui_test_interrupt(vui_window *w, int32_t which, int32_t on) {
  @autoreleasepool {
    NSNotificationCenter *center = NSNotificationCenter.defaultCenter;
    if (which == 0) {
      [center postNotificationName:on ? NSMenuDidBeginTrackingNotification
                                      : NSMenuDidEndTrackingNotification
                            object:NSApp.mainMenu];
    } else if (which == 1) {
      [center postNotificationName:on ? NSWindowWillBeginSheetNotification
                                      : NSWindowDidEndSheetNotification
                            object:w->window];
    } else if (which == 3) {
      on ? [w->window resignKeyWindow] : [w->window becomeKeyWindow];
    } else {
      w->elsewhere = on;
      [NSWorkspace.sharedWorkspace.notificationCenter
          postNotificationName:NSWorkspaceActiveSpaceDidChangeNotification
                        object:NSWorkspace.sharedWorkspace];
    }
  }
}
Class vui_window_class(void) { return ghosts ? [VuiGhost class] : [NSWindow class]; }

void vui_test_minimise(vui_window *w, int32_t on) {
  @autoreleasepool {
    on ? [w->window miniaturize:nil] : [w->window deminiaturize:nil];
  }
}

static NSMutableString *times;

void vui_test_live_resize(vui_window *w, double width, double height, int32_t steps,
                          double interval) {
  // Through the window, not `w`, which is gone once the program closes it in the middle.
  NSWindow *window = w->window;
  NSSize from = w->view.bounds.size;
  NSNotificationCenter *center = NSNotificationCenter.defaultCenter;
  void (^step)(int) = ^(int i) {
    VuiWindowDelegate *d = (VuiWindowDelegate *)window.delegate;
    if (!d) {
      return;
    }
    double part = (double)i / steps, began = CACurrentMediaTime();
    vui_window_set_size(d->w, from.width + (width - from.width) * part,
                        from.height + (height - from.height) * part);
    [times appendFormat:@"%.3f ", (CACurrentMediaTime() - began) * 1000];
  };
  [times release];
  times = [[NSMutableString alloc] init];
  CFRunLoopPerformBlock(CFRunLoopGetMain(), kCFRunLoopCommonModes, ^{
    [center postNotificationName:NSWindowWillStartLiveResizeNotification object:window];
    if (interval <= 0) {
      for (int i = 1; i <= steps; i++) {
        step(i);
      }
      [center postNotificationName:NSWindowDidEndLiveResizeNotification object:window];
      return;
    }
    __block int i = 0;
    [NSTimer scheduledTimerWithTimeInterval:interval
                                    repeats:YES
                                      block:^(NSTimer *t) {
                                        step(++i);
                                        if (i == steps) {
                                          [t invalidate];
                                          [center postNotificationName:
                                                      NSWindowDidEndLiveResizeNotification
                                                                object:window];
                                        }
                                      }];
  });
  CFRunLoopWakeUp(CFRunLoopGetMain());
}
const char *vui_test_resize_times(void) { return times ? times.UTF8String : ""; }

// In the place of the view's own NSTextInputContext, whose answers would follow the Mac's input
// source: at a key it makes the calls it was given.
@interface VuiTestInput : NSTextInputContext {
 @public
  NSMutableArray<void (^)(id<NSTextInputClient>, NSEvent *)> *calls;
}
@end
@implementation VuiTestInput
- (BOOL)handleEvent:(NSEvent *)e {
  NSArray *now = [[calls copy] autorelease];
  [calls removeAllObjects];
  for (void (^call)(id<NSTextInputClient>, NSEvent *) in now) {
    call(self.client, e);
  }
  return YES;
}
- (void)dealloc {
  [calls release];
  [super dealloc];
}
@end

static NSRange range_of(int64_t from, int64_t to) {
  return from < 0 ? NSMakeRange(NSNotFound, 0)
                  : NSMakeRange((NSUInteger)from, (NSUInteger)(to - from));
}

void vui_test_ime(vui_window *w, int32_t call, const char *text, int64_t from, int64_t to,
                  int64_t replace_from, int64_t replace_to, int64_t clause_from,
                  int64_t clause_to) {
  @autoreleasepool {
    VuiTestInput *ime = (VuiTestInput *)w->view->stand_in;
    if (!ime) {
      ime = [[VuiTestInput alloc] initWithClient:w->view];
      ime->calls = [[NSMutableArray alloc] init];
      w->view->stand_in = ime;
    }
    if (call < 0) {
      return;
    }
    NSString *s = vui_string(text);
    NSMutableAttributedString *styled =
        [[[NSMutableAttributedString alloc] initWithString:s] autorelease];
    if (clause_from >= 0) {
      // As Apple's Japanese input method shows it: thin lines, a thick one for the clause.
      [styled addAttribute:NSUnderlineStyleAttributeName
                     value:@(NSUnderlineStyleSingle)
                     range:NSMakeRange(0, s.length)];
      [styled addAttribute:NSUnderlineStyleAttributeName
                     value:@(NSUnderlineStyleThick)
                     range:range_of(clause_from, clause_to)];
    }
    NSRange replace = range_of(replace_from, replace_to);
    [ime->calls addObject:[[^(id<NSTextInputClient> client, NSEvent *e) {
      switch (call) {
        case 0:
          [client setMarkedText:clause_from < 0 ? (id)s : styled
                  selectedRange:range_of(from, to)
               replacementRange:replace];
          break;
        case 1:
          [client insertText:s replacementRange:replace];
          break;
        case 2:
          [client unmarkText];
          break;
        case 4:
          [(VuiView *)client selectFrom:from to:to];
          break;
        default: {
          // None named: what AppKit makes of the key. Of those that come here so it is Return or Escape (53).
          BOOL escape = e.type == NSEventTypeKeyDown && e.keyCode == 53;
          SEL own = escape ? @selector(cancelOperation:) : @selector(insertNewline:);
          [client doCommandBySelector:s.length ? NSSelectorFromString(s) : own];
        }
      }
    } copy] autorelease]];
  }
}

void vui_test_ime_run(vui_window *w) {
  @autoreleasepool {
    [w->view->stand_in handleEvent:NSApp.currentEvent];
  }
}

static char words[4096];

const char *vui_test_state(vui_window *w) {
  @autoreleasepool {
    NSWindow *window = w->window;
    BOOL title = window.titleVisibility == NSWindowTitleVisible;
    BOOL buttons = ![window standardWindowButton:NSWindowCloseButton].hidden;
    NSArray<NSWindow *> *order = NSApp.orderedWindows;
    NSUInteger at = [order indexOfObject:window];
    int behind = 0;
    for (NSUInteger i = at; i != NSNotFound && i < order.count; i++) {
      behind += order[i] != window && order[i].visible;
    }
    snprintf(words, sizeof words,
             "minimum %gx%g; %s; in front of %d; dragged %d; changes %d; asked %d; "
             "pointer %s, %s, at %g,%g; frames %s",
             window.contentMinSize.width, window.contentMinSize.height,
             title ? (buttons ? "title and buttons" : "title") : (buttons ? "buttons" : "nothing"),
             behind, w->dragged, w->changes, w->asked,
             played.hidden ? "hidden" : "shown", played.parted ? "parted" : "with the mouse",
             played.at.x, played.at.y,
             ((CAMetalLayer *)w->view.layer).presentsWithTransaction ? "with the resize"
                                                                    : "on their own");
    return words;
  }
}

const char *vui_test_ime_state(vui_window *w, int64_t from, int64_t to) {
  @autoreleasepool {
    id<NSTextInputClient> view = w->view;
    NSRange s = view.selectedRange, m = view.markedRange, at = {0, 0};
    NSAttributedString *t = [view attributedSubstringForProposedRange:range_of(from, to)
                                                          actualRange:&at];
    NSString *mark = view.hasMarkedText
                         ? [NSString stringWithFormat:@"%lu+%lu", m.location, m.length]
                         : (m.location == NSNotFound ? @"none" : @"wrong");
    NSString *text = t ? [NSString stringWithFormat:@"text \"%@\" at %lu+%lu", t.string,
                                                    at.location, at.length]
                       : @"no text";
    snprintf(words, sizeof words, "selected %lu+%lu marked %s %s", s.location, s.length,
             mark.UTF8String, text.UTF8String);
    return words;
  }
}

const char *vui_test_ime_rect(vui_window *w) {
  @autoreleasepool {
    NSRect r = [w->view firstRectForCharacterRange:NSMakeRange(0, 0) actualRange:NULL];
    // The content's place on the screen by another way than the view's own conversion.
    NSRect c = [w->window contentRectForFrameRect:w->window.frame];
    snprintf(words, sizeof words, "%g,%g %gx%g", r.origin.x - c.origin.x,
             NSMaxY(c) - NSMaxY(r), r.size.width, r.size.height);
    return words;
  }
}
