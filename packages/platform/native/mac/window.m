// Windows: an NSWindow whose content view draws into a CAMetalLayer, its input as events.
#import "mac.h"

vui_event vui_event_of(vui_window *w, int32_t kind) {
  vui_event e = {0};
  e.kind = kind;
  e.window = w;
  return e;
}

int32_t vui_mods(NSEventModifierFlags f) {
  return ((f & NSEventModifierFlagShift) ? 1 : 0) | ((f & NSEventModifierFlagControl) ? 2 : 0) |
         ((f & NSEventModifierFlagOption) ? 4 : 0) | ((f & NSEventModifierFlagCommand) ? 8 : 0) |
         ((f & NSEventModifierFlagCapsLock) ? 16 : 0);
}

void vui_push_size(vui_window *w) {
  NSSize s = w->view.bounds.size;
  double scale = w->window.backingScaleFactor;
  CAMetalLayer *layer = (CAMetalLayer *)w->view.layer;
  layer.contentsScale = scale;
  vui_event e = vui_event_of(w, VUI_RESIZE);
  e.x = s.width;
  e.y = s.height;
  e.z = scale;
  e.a = vui_own(w);
  vui_push(e);
}

@implementation VuiView
- (CALayer *)makeBackingLayer {
  CAMetalLayer *layer = [CAMetalLayer layer];
  // While a resize outruns the drawing, the old frame stays put instead of stretching.
  layer.contentsGravity = kCAGravityTopLeft;
  layer.allowsNextDrawableTimeout = YES;
  return layer;
}
- (BOOL)isFlipped { return YES; }
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent *)e { return YES; }
- (BOOL)wantsUpdateLayer { return YES; }
// Under a title bar too, a press is the program's: it drags the window itself (`vui_window_drag`).
- (BOOL)mouseDownCanMoveWindow { return NO; }

- (void)updateTrackingAreas {
  [super updateTrackingAreas];
  if (tracking) {
    [self removeTrackingArea:tracking];
    [tracking release];
  }
  tracking = [[NSTrackingArea alloc]
      initWithRect:NSZeroRect
           options:NSTrackingMouseMoved | NSTrackingMouseEnteredAndExited |
                   NSTrackingActiveInKeyWindow | NSTrackingInVisibleRect
             owner:self
          userInfo:nil];
  [self addTrackingArea:tracking];
}
- (void)dealloc {
  [tracking release];
  [press release];
  [cursor release];
  [context release];
  [marked release];
  [stand_in release];
  [super dealloc];
}

- (void)setFrameSize:(NSSize)size {
  [super setFrameSize:size];
  if (w && w->window) {
    vui_push_size(w);
    // Inside a live resize AppKit shows the new size when this returns: draw it first.
    vui_turn_now();
  }
}
- (void)viewDidChangeBackingProperties {
  [super viewDidChangeBackingProperties];
  if (w && w->window) {
    vui_push_size(w);
    vui_wake(NULL);
  }
}

- (void)frame:(CADisplayLink *)link {
  link.paused = YES;
  [self frameAt:link.targetTimestamp every:link.duration];
}
- (void)frameAt:(double)time every:(double)interval {
  vui_event e = vui_event_of(w, VUI_FRAME);
  e.x = time;
  e.y = interval;
  vui_push(e);
  vui_turn_now();
}
// The display's link is silent while the window is hidden or the display is off. A program that keeps
// itself up to date by frames would stand still, so one that is this late (s) comes without it.
static const double LATE = 0.25;
// A test's window that plays being shown has no display either: it gets frames as one on a display would.
static double late(vui_window *w) { return w->ghost && vui_window_visible(w) ? 1 / 60.0 : LATE; }
- (void)watch {
  w->watched = 1;
  double left = w->asked_at + late(w) - CACurrentMediaTime();
  // The block keeps the view; a closed window has left it by then.
  dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(fmax(left, 0.001) * NSEC_PER_SEC)),
                 dispatch_get_main_queue(), ^{
                   if (!self->w) return;
                   self->w->watched = 0;
                   if (self->w->link.paused) return;
                   if (CACurrentMediaTime() - self->w->asked_at < late(self->w)) {
                     [self watch];
                     return;
                   }
                   self->w->link.paused = YES;
                   [self frameAt:CACurrentMediaTime() every:late(self->w)];
                 });
}

- (void)mouse:(NSEvent *)e button:(int)button down:(int)down {
  // (A number may come out of the OS negative.)
  if (button < 0 || button >= VUI_BUTTONS || (!down && !w->buttons[button])) {
    return; // told up already
  }
  w->buttons[button] = down;
  NSPoint p = [self convertPoint:e.locationInWindow fromView:nil];
  vui_event ev = vui_event_of(w, VUI_MOUSE_BUTTON);
  ev.a = button;
  ev.b = down;
  ev.c = vui_mods(e.modifierFlags);
  ev.d = (int32_t)e.clickCount;
  ev.x = p.x;
  ev.y = p.y;
  ev.z = e.timestamp;
  vui_push(ev);
  vui_wake(NULL);
}
- (void)moved:(NSEvent *)e {
  if (e.type == NSEventTypeMouseMoved) {
    // Not a drag, so none is down: a release went elsewhere (the window was dragged by it).
    vui_buttons_up(w, 0);
  }
  if (w->locked) {
    vui_mouse_delta(w, e);
    return;
  }
  NSPoint p = [self convertPoint:e.locationInWindow fromView:nil];
  vui_event ev = vui_event_of(w, VUI_MOUSE_MOVE);
  ev.c = vui_mods(e.modifierFlags);
  ev.x = p.x;
  ev.y = p.y;
  ev.z = e.timestamp;
  vui_push(ev);
  vui_wake(NULL);
}
- (void)mouseDown:(NSEvent *)e {
  [press release];
  press = [e retain];
  // As everywhere on the Mac: with Control held it is the right button.
  secondary = (e.modifierFlags & NSEventModifierFlagControl) != 0;
  [self mouse:e button:secondary down:1];
}
- (void)mouseUp:(NSEvent *)e {
  [press release];
  press = nil;
  [self mouse:e button:secondary down:0];
}
- (void)rightMouseDown:(NSEvent *)e { [self mouse:e button:1 down:1]; }
- (void)rightMouseUp:(NSEvent *)e { [self mouse:e button:1 down:0]; }
- (void)otherMouseDown:(NSEvent *)e { [self mouse:e button:(int)e.buttonNumber down:1]; }
- (void)otherMouseUp:(NSEvent *)e { [self mouse:e button:(int)e.buttonNumber down:0]; }
- (void)mouseMoved:(NSEvent *)e { [self moved:e]; }
- (void)mouseDragged:(NSEvent *)e { [self moved:e]; }
- (void)rightMouseDragged:(NSEvent *)e { [self moved:e]; }
- (void)otherMouseDragged:(NSEvent *)e { [self moved:e]; }
- (void)mouseExited:(NSEvent *)e {
  vui_push(vui_event_of(w, VUI_MOUSE_LEAVE));
  vui_wake(NULL);
}
static int32_t phase_of(NSEvent *e) {
  NSEventPhase p = e.phase, glide = e.momentumPhase;
  if (glide != NSEventPhaseNone) {
    return glide & (NSEventPhaseEnded | NSEventPhaseCancelled) ? VUI_PHASE_STOP : VUI_PHASE_GLIDE;
  }
  if (p == NSEventPhaseNone) return VUI_PHASE_NONE;
  if (p & NSEventPhaseMayBegin) return VUI_PHASE_REST;
  if (p & NSEventPhaseBegan) return VUI_PHASE_BEGIN;
  return p & (NSEventPhaseEnded | NSEventPhaseCancelled) ? VUI_PHASE_END : VUI_PHASE_MOVE;
}
- (void)scrollWheel:(NSEvent *)e {
  vui_event ev = vui_event_of(w, VUI_SCROLL);
  // One without a window (a program's own) has its place on the screen.
  NSPoint p = e.window ? e.locationInWindow : [w->window convertPointFromScreen:e.locationInWindow];
  p = [self convertPoint:p fromView:nil];
  ev.at_x = p.x;
  ev.at_y = p.y;
  ev.z = e.timestamp > 0 ? e.timestamp : CACurrentMediaTime();
  ev.b = phase_of(e);
  double unit = e.hasPreciseScrollingDeltas ? 1 : 16;
  ev.a = e.hasPreciseScrollingDeltas ? 1 : 0;
  ev.c = vui_mods(e.modifierFlags);
  ev.x = e.scrollingDeltaX * unit;
  ev.y = e.scrollingDeltaY * unit;
  vui_push(ev);
  vui_wake(NULL);
}

// Two fingers apart or together. AppKit gives no other event of theirs meanwhile.
- (void)magnifyWithEvent:(NSEvent *)e {
  vui_event ev = vui_event_of(w, VUI_PINCH);
  NSPoint p = [self convertPoint:e.locationInWindow fromView:nil];
  NSEventPhase phase = e.phase;
  // One that was another gesture after all is undone.
  BOOL back = (phase & NSEventPhaseCancelled) != 0;
  if (phase & NSEventPhaseBegan) {
    pinched = 1;
  }
  if (!back) {
    pinched *= 1 + e.magnification;
  }
  ev.x = back ? 1 / pinched - 1 : e.magnification;
  ev.b = phase & NSEventPhaseBegan                              ? VUI_PHASE_BEGIN
         : phase & (NSEventPhaseEnded | NSEventPhaseCancelled) ? VUI_PHASE_END
                                                               : VUI_PHASE_MOVE;
  ev.c = vui_mods(e.modifierFlags);
  ev.z = e.timestamp > 0 ? e.timestamp : CACurrentMediaTime();
  ev.at_x = p.x;
  ev.at_y = p.y;
  vui_push(ev);
  vui_wake(NULL);
}

// AppKit asks for this while the window has the keyboard, and gives the pointer the shape over it.
- (void)resetCursorRects {
  [self addCursorRect:self.bounds cursor:cursor ?: NSCursor.arrowCursor];
}

// What the key types with these held, as a code point; 0: nothing. AppKit has characters of its own for arrows and the like.
static uint32_t types(NSEvent *e, NSEventModifierFlags held) {
  NSString *s = [e charactersByApplyingModifiers:held];
  if (!s.length) {
    return 0;
  }
  unichar c = [s characterAtIndex:0];
  if (s.length > 1 && CFStringIsSurrogateHighCharacter(c)) {
    return CFStringGetLongCharacterForSurrogatePair(c, [s characterAtIndex:1]);
  }
  return c <= 0x20 || c == 0x7F || (c >= 0xF700 && c <= 0xF8FF) ? 0 : c;
}

- (void)key:(NSEvent *)e action:(int)action {
  uint8_t *down = &w->keys[e.keyCode & 255];
  if (!action && !*down) {
    return; // told up already, or its press was not for us
  }
  *down = action != 0;
  vui_event ev = vui_event_of(w, VUI_KEY);
  ev.a = vui_key_of(e.keyCode);
  ev.b = action;
  ev.c = vui_mods(e.modifierFlags);
  ev.d = e.keyCode;
  if (action) {
    // With Command, as menus ask: a layout without Latin letters gives them then, and "Dvorak - QWERTY Command" other ones.
    ev.x = types(e, NSEventModifierFlagCommand);
    ev.y = types(e, NSEventModifierFlagCommand | NSEventModifierFlagShift);
  }
  vui_push(ev);
  vui_wake(NULL);
}
- (void)flagsChanged:(NSEvent *)e {
  // `own`: the bit of that key alone (IOLLEvent.h); `both`: of the two of a kind.
  static const struct {
    unsigned short code;
    NSEventModifierFlags flag;
    NSUInteger own, both;
  } keys[] = {{56, NSEventModifierFlagShift, 0x2, 0x6},
              {60, NSEventModifierFlagShift, 0x4, 0x6},
              {59, NSEventModifierFlagControl, 0x1, 0x2001},
              {62, NSEventModifierFlagControl, 0x2000, 0x2001},
              {58, NSEventModifierFlagOption, 0x20, 0x60},
              {61, NSEventModifierFlagOption, 0x40, 0x60},
              {55, NSEventModifierFlagCommand, 0x8, 0x18},
              {54, NSEventModifierFlagCommand, 0x10, 0x18}};
  for (unsigned i = 0; i < sizeof keys / sizeof *keys; i++) {
    if (keys[i].code == e.keyCode) {
      NSUInteger f = e.modifierFlags;
      // A program that sends keys may leave out whose the flag is: then it changes with each event.
      BOOL down = (f & keys[i].both) ? (f & keys[i].own) != 0 : !w->keys[e.keyCode];
      [self key:e action:(f & keys[i].flag) && down];
    }
  }
}
@end

@implementation VuiWindowDelegate
- (BOOL)windowShouldClose:(NSWindow *)sender {
  vui_push(vui_event_of(w, VUI_CLOSE));
  vui_wake(NULL);
  return NO;
}
// During a live resize a frame reaches the screen in the same transaction as the window's new edge, not
// when the GPU happens to be done: else the content trails the edge. It costs a wait for the GPU to
// take the frame, so only then. (wgpu looks at the layer at each frame, and presents to suit.)
- (void)resizing:(BOOL)on {
  w->resizing = on;
  ((CAMetalLayer *)w->view.layer).presentsWithTransaction = on;
}
- (void)windowWillStartLiveResize:(NSNotification *)n { [self resizing:YES]; }
- (void)windowDidEndLiveResize:(NSNotification *)n {
  [self resizing:NO];
  vui_look_zoomed(w, 1);
  vui_push_size(w);
  vui_wake(NULL);
}
- (void)windowDidBecomeKey:(NSNotification *)n {
  w->key = 1;
  vui_keyboard(w);
}
- (void)windowDidResignKey:(NSNotification *)n {
  w->key = 0;
  vui_keyboard(w);
}
- (void)windowWillBeginSheet:(NSNotification *)n {
  w->covered = 1;
  vui_keyboard(w);
}
- (void)windowDidEndSheet:(NSNotification *)n {
  w->covered = 0;
  vui_keyboard(w);
}
- (void)windowDidMove:(NSNotification *)n {
  vui_look_zoomed(w, 0); // dragged away it is no longer
  vui_moved(w);
}
// Its top or left edge dragged.
- (void)windowDidResize:(NSNotification *)n {
  vui_moved(w);
  vui_look_zoomed(w, 0);
}
// As large as its screen, not as large as AppKit thinks its content needs.
- (NSRect)windowWillUseStandardFrame:(NSWindow *)window defaultFrame:(NSRect)usual {
  return window.screen ? window.screen.visibleFrame : usual;
}
// Before the first size on the way there, or back.
- (BOOL)windowShouldZoom:(NSWindow *)window toFrame:(NSRect)to {
  w->zooming = 1;
  w->goal = to;
  return YES;
}
// Full screen may have been asked for meanwhile.
- (void)windowDidDeminiaturize:(NSNotification *)n { vui_settle(w); }
- (void)windowWillEnterFullScreen:(NSNotification *)n { vui_full_screen_starts(w, 1); }
- (void)windowWillExitFullScreen:(NSNotification *)n { vui_full_screen_starts(w, 0); }
- (void)windowDidEnterFullScreen:(NSNotification *)n { vui_full_screen_ends(w, 1); }
- (void)windowDidExitFullScreen:(NSNotification *)n { vui_full_screen_ends(w, 0); }
- (void)windowDidFailToEnterFullScreen:(NSWindow *)window { vui_full_screen_ends(w, 0); }
- (void)windowDidFailToExitFullScreen:(NSWindow *)window { vui_full_screen_ends(w, 1); }
@end

NSWindowStyleMask vui_style_of(int32_t title_bar) {
  return NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable |
         NSWindowStyleMaskResizable | (title_bar ? NSWindowStyleMaskFullSizeContentView : 0);
}

static int32_t windows; // there are now
int32_t vui_test_windows(void) { return windows; }

vui_window *vui_window_open(const char *title, double x, double y, double width, double height,
                            int32_t title_bar, int32_t flags) {
  @autoreleasepool {
    vui_window *w = calloc(1, sizeof *w);
    if (!w) {
      return NULL;
    }
    NSWindow *window = [[vui_window_class() alloc] initWithContentRect:NSMakeRect(0, 0, width, height)
                                                   styleMask:vui_style_of(title_bar)
                                                     backing:NSBackingStoreBuffered
                                                       defer:NO];
    if (!window) {
      free(w);
      return NULL;
    }
    window.releasedWhenClosed = NO;
    window.title = [NSString stringWithUTF8String:title] ?: @"";
    window.collectionBehavior = NSWindowCollectionBehaviorFullScreenPrimary;
    window.contentMinSize = NSMakeSize(0, 0);
    if (title_bar) {
      window.titlebarAppearsTransparent = YES;
      window.titleVisibility = NSWindowTitleHidden;
    }
    if (title_bar == 2) {
      [window standardWindowButton:NSWindowCloseButton].hidden = YES;
      [window standardWindowButton:NSWindowMiniaturizeButton].hidden = YES;
      [window standardWindowButton:NSWindowZoomButton].hidden = YES;
    }
    w->solids = -1;
    VuiView *view = [[VuiView alloc] initWithFrame:NSMakeRect(0, 0, width, height)];
    view.wantsLayer = YES;
    if (title_bar == 2 && (flags & VUI_WINDOW_CLEAR)) {
      w->flags = VUI_WINDOW_CLEAR;
      window.opaque = NO;
      window.backgroundColor = NSColor.clearColor;
      window.hasShadow = NO;
      view.layer.opaque = NO;
    }
    view.layerContentsRedrawPolicy = NSViewLayerContentsRedrawDuringViewResize;
    VuiWindowDelegate *delegate = [[VuiWindowDelegate alloc] init];
    view->w = w;
    delegate->w = w;
    window.contentView = view;
    [window makeFirstResponder:view];
    w->view = view;
    w->delegate = delegate;
    // Kept by the run loop until `invalidate`; paused until a frame is asked for.
    w->link = [[view displayLinkWithTarget:view selector:@selector(frame:)] retain];
    w->link.paused = YES;
    [w->link addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
    w->window = window;
    w->ghost = [window class] != [NSWindow class];
    vui_window_set_on_top(w, (flags & VUI_WINDOW_ON_TOP) != 0);
    vui_push_size(w);
    vui_pads_greet(w);
    [window center];
    vui_window_set_position(w, isnan(x) ? vui_window_x(w) : x, isnan(y) ? vui_window_y(w) : y);
    w->x = vui_window_x(w);
    w->y = vui_window_y(w);
    // From here on: its first place is no move.
    window.delegate = delegate;
    windows++;
    return w;
  }
}

void vui_window_close(vui_window *w) {
  @autoreleasepool {
    vui_input_closed(w);
    [w->link invalidate];
    [w->link release];
    w->window.delegate = nil;
    [w->window orderOut:nil];
    [w->window close];
    w->view->w = NULL;
    vui_forget(w);
    [w->view release];
    [w->delegate release];
    [w->window release];
    free(w->solid);
    free(w);
    windows--;
  }
}

int32_t vui_window_flags(vui_window *w) { return w->flags; }
int32_t vui_window_set_on_top(vui_window *w, int32_t on) {
  w->window.level = on ? NSFloatingWindowLevel : NSNormalWindowLevel;
  w->flags = on ? w->flags | VUI_WINDOW_ON_TOP : w->flags & ~VUI_WINDOW_ON_TOP;
  return on != 0;
}
void vui_window_set_solid(vui_window *w, const double *parts, int32_t count) {
  if (!(w->flags & VUI_WINDOW_CLEAR)) {
    return;
  }
  size_t size = count > 0 ? 4 * (size_t)count * sizeof *parts : 0;
  free(w->solid);
  w->solid = size ? memcpy(malloc(size), parts, size) : NULL;
  w->solids = count < 0 ? -1 : count;
}
int vui_solid_at(vui_window *w, double x, double y) {
  for (int32_t i = 0; i < w->solids; i++) {
    const double *p = w->solid + 4 * i;
    if (x >= p[0] && y >= p[1] && x < p[0] + p[2] && y < p[1] + p[3]) {
      return 1;
    }
  }
  return w->solids < 0;
}

void vui_window_set_title(vui_window *w, const char *title) {
  @autoreleasepool {
    w->window.title = [NSString stringWithUTF8String:title] ?: @"";
  }
}
void vui_window_set_cursor(vui_window *w, const char *name) {
  @autoreleasepool {
    NSCursor *old = w->view->cursor;
    w->view->cursor = [vui_cursor_of(name) retain];
    [old release];
    [w->window invalidateCursorRectsForView:w->view];
    // While a button is down AppKit leaves the shape alone.
    if (w->view->press && w->window.keyWindow) {
      [w->view->cursor set];
    }
  }
}
double vui_window_width(vui_window *w) { return w->view.bounds.size.width; }
double vui_window_height(vui_window *w) { return w->view.bounds.size.height; }
double vui_window_scale(vui_window *w) { return w->window.backingScaleFactor; }
void vui_window_request_frame(vui_window *w) {
  if (!w->link.paused) return;  // asked already
  w->link.paused = NO;
  w->asked_at = CACurrentMediaTime();
  if (!w->watched) [w->view watch];
}
void *vui_window_surface(vui_window *w) { return w->view.layer; }
int32_t vui_window_resizing(vui_window *w) { return w->resizing; }
