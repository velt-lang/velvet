// Windows: an NSWindow whose content view draws into a CAMetalLayer, its input as events.
#import "mac.h"

@interface VuiWindowDelegate : NSObject <NSWindowDelegate> {
 @public
  vui_window *w;
}
@end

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

static void push_size(vui_window *w) {
  NSSize s = w->view.bounds.size;
  double scale = w->window.backingScaleFactor;
  CAMetalLayer *layer = (CAMetalLayer *)w->view.layer;
  layer.contentsScale = scale;
  vui_event e = vui_event_of(w, VUI_RESIZE);
  e.x = s.width;
  e.y = s.height;
  e.z = scale;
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
  [context release];
  [marked release];
  [stand_in release];
  [super dealloc];
}

- (void)setFrameSize:(NSSize)size {
  [super setFrameSize:size];
  if (w && w->window) {
    push_size(w);
    // Inside a live resize AppKit shows the new size when this returns: draw it first.
    vui_turn_now();
  }
}
- (void)viewDidChangeBackingProperties {
  [super viewDidChangeBackingProperties];
  if (w && w->window) {
    push_size(w);
    vui_wake(NULL);
  }
}

- (void)frame:(CADisplayLink *)link {
  link.paused = YES;
  vui_event e = vui_event_of(w, VUI_FRAME);
  e.x = link.targetTimestamp;
  e.y = link.duration;
  vui_push(e);
  vui_turn_now();
}

- (void)mouse:(NSEvent *)e button:(int)button down:(int)down {
  NSPoint p = [self convertPoint:e.locationInWindow fromView:nil];
  vui_event ev = vui_event_of(w, VUI_MOUSE_BUTTON);
  ev.a = button;
  ev.b = down;
  ev.c = vui_mods(e.modifierFlags);
  ev.d = (int32_t)e.clickCount;
  ev.x = p.x;
  ev.y = p.y;
  vui_push(ev);
  vui_wake(NULL);
}
- (void)moved:(NSEvent *)e {
  NSPoint p = [self convertPoint:e.locationInWindow fromView:nil];
  vui_event ev = vui_event_of(w, VUI_MOUSE_MOVE);
  ev.c = vui_mods(e.modifierFlags);
  ev.x = p.x;
  ev.y = p.y;
  vui_push(ev);
  vui_wake(NULL);
}
- (void)mouseDown:(NSEvent *)e { [self mouse:e button:0 down:1]; }
- (void)mouseUp:(NSEvent *)e { [self mouse:e button:0 down:0]; }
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
- (void)scrollWheel:(NSEvent *)e {
  vui_event ev = vui_event_of(w, VUI_SCROLL);
  double unit = e.hasPreciseScrollingDeltas ? 1 : 16;
  ev.a = e.hasPreciseScrollingDeltas ? 1 : 0;
  ev.c = vui_mods(e.modifierFlags);
  ev.x = e.scrollingDeltaX * unit;
  ev.y = e.scrollingDeltaY * unit;
  vui_push(ev);
  vui_wake(NULL);
}

- (void)key:(NSEvent *)e action:(int)action {
  vui_event ev = vui_event_of(w, VUI_KEY);
  ev.a = vui_key_of(e.keyCode);
  ev.b = action;
  ev.c = vui_mods(e.modifierFlags);
  ev.d = e.keyCode;
  vui_push(ev);
  vui_wake(NULL);
}
- (void)flagsChanged:(NSEvent *)e {
  static const struct { unsigned short code; NSEventModifierFlags flag; } keys[] = {
      {56, NSEventModifierFlagShift},   {60, NSEventModifierFlagShift},
      {59, NSEventModifierFlagControl}, {62, NSEventModifierFlagControl},
      {58, NSEventModifierFlagOption},  {61, NSEventModifierFlagOption},
      {55, NSEventModifierFlagCommand}, {54, NSEventModifierFlagCommand}};
  for (unsigned i = 0; i < sizeof keys / sizeof *keys; i++) {
    if (keys[i].code == e.keyCode) {
      [self key:e action:(e.modifierFlags & keys[i].flag) ? 1 : 0];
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
- (void)windowWillStartLiveResize:(NSNotification *)n { w->resizing = 1; }
- (void)windowDidEndLiveResize:(NSNotification *)n {
  w->resizing = 0;
  push_size(w);
  vui_wake(NULL);
}
- (void)focus:(int)gained {
  vui_event e = vui_event_of(w, VUI_FOCUS);
  e.a = gained;
  vui_push(e);
  vui_wake(NULL);
}
- (void)windowDidBecomeKey:(NSNotification *)n { [self focus:1]; }
- (void)windowDidResignKey:(NSNotification *)n { [self focus:0]; }
@end

vui_window *vui_window_open(const char *title, double width, double height, int32_t visible) {
  @autoreleasepool {
    vui_window *w = calloc(1, sizeof *w);
    if (!w) {
      return NULL;
    }
    NSWindowStyleMask style = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                              NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable;
    NSWindow *window = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, width, height)
                                                   styleMask:style
                                                     backing:NSBackingStoreBuffered
                                                       defer:NO];
    if (!window) {
      free(w);
      return NULL;
    }
    window.releasedWhenClosed = NO;
    window.title = [NSString stringWithUTF8String:title] ?: @"";
    VuiView *view = [[VuiView alloc] initWithFrame:NSMakeRect(0, 0, width, height)];
    view.wantsLayer = YES;
    view.layerContentsRedrawPolicy = NSViewLayerContentsRedrawDuringViewResize;
    VuiWindowDelegate *delegate = [[VuiWindowDelegate alloc] init];
    view->w = w;
    delegate->w = w;
    window.contentView = view;
    window.delegate = delegate;
    [window makeFirstResponder:view];
    w->view = view;
    w->delegate = delegate;
    // Kept by the run loop until `invalidate`; paused until a frame is asked for.
    w->link = [[view displayLinkWithTarget:view selector:@selector(frame:)] retain];
    w->link.paused = YES;
    [w->link addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
    w->window = window;
    push_size(w);
    [window center];
    if (visible) {
      [window makeKeyAndOrderFront:nil];
      [NSApp activate];
    }
    return w;
  }
}

void vui_window_close(vui_window *w) {
  @autoreleasepool {
    [w->link invalidate];
    [w->link release];
    w->window.delegate = nil;
    [w->window orderOut:nil];
    [w->window close];
    w->view->w = NULL;
    [w->view release];
    [w->delegate release];
    [w->window release];
    free(w);
  }
}

void vui_window_set_title(vui_window *w, const char *title) {
  @autoreleasepool {
    w->window.title = [NSString stringWithUTF8String:title] ?: @"";
  }
}
void vui_window_set_size(vui_window *w, double width, double height) {
  @autoreleasepool {
    [w->window setContentSize:NSMakeSize(width, height)];
  }
}
double vui_window_width(vui_window *w) { return w->view.bounds.size.width; }
double vui_window_height(vui_window *w) { return w->view.bounds.size.height; }
double vui_window_scale(vui_window *w) { return w->window.backingScaleFactor; }
void vui_window_request_frame(vui_window *w) { w->link.paused = NO; }
void *vui_window_surface(vui_window *w) { return w->view.layer; }
int32_t vui_window_resizing(vui_window *w) { return w->resizing; }
