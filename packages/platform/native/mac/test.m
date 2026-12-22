// Tests: input as the OS gives it, and a stand-in for the input method. Nothing here reaches other
// apps, and nothing outside tests calls it.
#import "mac.h"

static NSEventModifierFlags flags_of(int32_t mods) {
  return ((mods & 1) ? NSEventModifierFlagShift : 0) | ((mods & 2) ? NSEventModifierFlagControl : 0) |
         ((mods & 4) ? NSEventModifierFlagOption : 0) | ((mods & 8) ? NSEventModifierFlagCommand : 0);
}

void vui_test_key(vui_window *w, int32_t os_key, const char *text, int32_t down, int32_t mods) {
  @autoreleasepool {
    NSString *s = [NSString stringWithUTF8String:text] ?: @"";
    NSEvent *e = [NSEvent keyEventWithType:down ? NSEventTypeKeyDown : NSEventTypeKeyUp
                                  location:NSZeroPoint
                             modifierFlags:flags_of(mods)
                                 timestamp:NSProcessInfo.processInfo.systemUptime
                              windowNumber:w->window.windowNumber
                                   context:nil
                                characters:s
               charactersIgnoringModifiers:s
                                 isARepeat:NO
                                   keyCode:(unsigned short)os_key];
    if (!down && (mods & 8)) {
      // The way that a release takes, which stops at NSApplication while Command is down.
      [NSApp sendEvent:e];
      return;
    }
    // To the window itself: NSApplication drops keys while no window of ours is the key window.
    [w->window sendEvent:e];
  }
}
void vui_test_modifier(vui_window *w, int32_t os_key, int32_t mods) {
  @autoreleasepool {
    NSEvent *e = [NSEvent keyEventWithType:NSEventTypeFlagsChanged
                                  location:NSZeroPoint
                             modifierFlags:flags_of(mods)
                                 timestamp:NSProcessInfo.processInfo.systemUptime
                              windowNumber:w->window.windowNumber
                                   context:nil
                                characters:@""
               charactersIgnoringModifiers:@""
                                 isARepeat:NO
                                   keyCode:(unsigned short)os_key];
    [w->window sendEvent:e];
  }
}

void vui_test_mouse(vui_window *w, int32_t button, int32_t down, double x, double y) {
  @autoreleasepool {
    NSEventType type = button == 1 ? (down ? NSEventTypeRightMouseDown : NSEventTypeRightMouseUp)
                                   : (down ? NSEventTypeLeftMouseDown : NSEventTypeLeftMouseUp);
    NSPoint p = [w->view convertPoint:NSMakePoint(x, y) toView:nil];
    NSEvent *e = [NSEvent mouseEventWithType:type
                                    location:p
                               modifierFlags:0
                                   timestamp:NSProcessInfo.processInfo.systemUptime
                                windowNumber:w->window.windowNumber
                                     context:nil
                                 eventNumber:0
                                  clickCount:1
                                    pressure:down ? 1 : 0];
    // To the view itself: a window off the screen finds no view under the pointer.
    if (button == 1) {
      down ? [w->view rightMouseDown:e] : [w->view rightMouseUp:e];
    } else {
      down ? [w->view mouseDown:e] : [w->view mouseUp:e];
    }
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

void vui_test_quit(void) {
  @autoreleasepool {
    [NSApp terminate:nil];
  }
}

@interface VuiGhost : NSWindow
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
- (void)makeKeyAndOrderFront:(id)sender {
  [self orderFront:sender];
  NSNotification *n = [NSNotification notificationWithName:@"ghost" object:self];
  if (ghost_key != self) {
    [ghost_key.delegate windowDidResignKey:n];
    ghost_key = self;
    [self.delegate windowDidBecomeKey:n];
  }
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
- (void)performWindowDragWithEvent:(NSEvent *)e {
  ((VuiWindowDelegate *)self.delegate)->w->dragged++;
}
@end

static int ghosts;
void vui_test_ghosts(int32_t on) { ghosts = on; }
Class vui_window_class(void) { return ghosts ? [VuiGhost class] : [NSWindow class]; }

void vui_test_minimise(vui_window *w, int32_t on) {
  @autoreleasepool {
    on ? [w->window orderOut:nil] : [w->window orderFront:nil];
    NSNotificationName name =
        on ? NSWindowDidMiniaturizeNotification : NSWindowDidDeminiaturizeNotification;
    [NSNotificationCenter.defaultCenter postNotificationName:name object:w->window];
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
  NSMutableArray<void (^)(id<NSTextInputClient>)> *calls;
}
@end
@implementation VuiTestInput
- (BOOL)handleEvent:(NSEvent *)e {
  NSArray *now = [[calls copy] autorelease];
  [calls removeAllObjects];
  for (void (^call)(id<NSTextInputClient>) in now) {
    call(self.client);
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
    [ime->calls addObject:[[^(id<NSTextInputClient> client) {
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
        default:
          [client doCommandBySelector:@selector(insertNewline:)];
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
             "pointer %s; frames %s",
             window.contentMinSize.width, window.contentMinSize.height,
             title ? (buttons ? "title and buttons" : "title") : (buttons ? "buttons" : "nothing"),
             behind, w->dragged, w->changes, w->asked,
             w->locks ? "locked" : "free",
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
