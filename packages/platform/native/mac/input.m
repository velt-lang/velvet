// What is held down, the pointer lock, and which window has the keyboard. A game acts on what is held:
// a release that never comes leaves its player running, so each press told is let go here at the latest
// when the keyboard goes elsewhere.
#import "mac.h"

static vui_window *keyed;
vui_window *vui_keyed(void) { return keyed; }

static void key_up(vui_window *w, int code, NSEventModifierFlags flags) {
  w->keys[code] = 0;
  vui_event e = vui_event_of(w, VUI_KEY);
  e.a = vui_key_of((unsigned short)code);
  e.c = vui_mods(flags);
  e.d = code;
  vui_push(e);
}

static void button_up(vui_window *w, int button) {
  w->buttons[button] = 0;
  NSPoint p = [w->view convertPoint:w->window.mouseLocationOutsideOfEventStream fromView:nil];
  vui_event e = vui_event_of(w, VUI_MOUSE_BUTTON);
  e.a = button;
  e.x = p.x;
  e.y = p.y;
  vui_push(e);
}

void vui_buttons_up(vui_window *w, NSUInteger still) {
  if ((still & 1) && w->view->press && w->view->secondary) {
    still |= 2; // the left one, told as the right one (Control-click)
  }
  for (int i = 0; i < VUI_BUTTONS; i++) {
    if (w->buttons[i] && !(still >> i & 1)) {
      button_up(w, i);
    }
  }
}

// How many menus are open. A menu takes all input for itself, and the window stays the key window.
static int menus;
int vui_has_input(const vui_window *w) { return !w->covered && !w->away && !menus; }

void vui_keyboard(vui_window *w) {
  int has = w->key && vui_has_input(w);
  if (has == w->focused) {
    return;
  }
  w->focused = has;
  if (has) {
    keyed = w;
  } else {
    // Whatever goes up from now on, another app may be told of it and not we.
    vui_window_lock_pointer(w, 0);
    for (int i = 0; i < 256; i++) {
      if (w->keys[i]) {
        key_up(w, i, 0);
      }
    }
    // A button that is really down stays the window's until it is up, wherever the pointer goes; but not
    // to a menu, which keeps the release. A ghost's never is.
    vui_buttons_up(w, w->ghost || w->key ? 0 : NSEvent.pressedMouseButtons);
    if (keyed == w) {
      vui_pads_silent();
      keyed = nil;
    }
  }
  vui_event e = vui_event_of(w, VUI_FOCUS);
  e.a = has;
  vui_push(e);
  if (has) {
    vui_pads_tell();
  }
  vui_wake(NULL);
}

void vui_input_closed(vui_window *w) {
  vui_window_lock_pointer(w, 0);
  if (keyed == w) {
    keyed = nil;
    vui_pads_silent();
  }
}

void vui_look_again(void) {
  for (NSWindow *window in NSApp.windows) {
    if ([window.delegate isKindOfClass:[VuiWindowDelegate class]]) {
      vui_window *w = ((VuiWindowDelegate *)window.delegate)->w;
      // On its way to full screen it is between two spaces.
      w->away = !w->changing && !window.onActiveSpace;
      vui_keyboard(w);
    }
  }
}

void vui_no_menu(void) { menus = 0; }

void vui_watch_interruptions(void) {
  NSNotificationCenter *center = NSNotificationCenter.defaultCenter;
  // Told of a menu as a whole, not of each one that opens out of it.
  [center addObserverForName:NSMenuDidBeginTrackingNotification
                      object:nil
                       queue:nil
                  usingBlock:^(NSNotification *n) {
                    menus++;
                    vui_look_again();
                  }];
  [center addObserverForName:NSMenuDidEndTrackingNotification
                      object:nil
                       queue:nil
                  usingBlock:^(NSNotification *n) {
                    menus = MAX(menus - 1, 0);
                    vui_look_again();
                  }];
  [NSWorkspace.sharedWorkspace.notificationCenter
      addObserverForName:NSWorkspaceActiveSpaceDidChangeNotification
                  object:nil
                   queue:nil
              usingBlock:^(NSNotification *n) {
                vui_look_again();
              }];
}

// NSApplication keeps the release of a key to itself while Command is down.
void vui_watch_releases(void) {
  static id watch;
  if (watch) {
    return;
  }
  watch = [[NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyUp
                                                 handler:^NSEvent *(NSEvent *e) {
                                                   NSView *view = e.window.contentView;
                                                   if (!(e.modifierFlags & NSEventModifierFlagCommand) ||
                                                       ![view isKindOfClass:[VuiView class]]) {
                                                     return e;
                                                   }
                                                   [view keyUp:e];
                                                   return nil;
                                                 }] retain];
}

// The lock is two states the window server keeps for this process while it is the active app: the
// pointer parted from the mouse, and hidden. It drops both when another app becomes active and when the
// process ends, however it ends; nothing is written anywhere that could outlive us.
static CGPoint where(void) {
  CGEventRef now = CGEventCreate(NULL);
  CGPoint p = CGEventGetLocation(now);
  CFRelease(now);
  return p;
}
const vui_pointer vui_real_pointer = {where, CGWarpMouseCursorPosition,
                                      CGAssociateMouseAndMouseCursorPosition};
vui_pointer vui_the_pointer = {where, CGWarpMouseCursorPosition,
                               CGAssociateMouseAndMouseCursorPosition};

int32_t vui_window_lock_pointer(vui_window *w, int32_t on) {
  @autoreleasepool {
    if (w->locked == !!on || (on && keyed != w)) {
      return w->locked;
    }
    w->locked = !!on;
    if (on) {
      w->pointer = vui_the_pointer.where();
      // In the middle: a click must not land in another app's window, nor on the title bar.
      NSRect r = [w->view convertRect:w->view.bounds toView:nil];
      r = [w->window convertRectToScreen:r];
      double top = NSMaxY(NSScreen.screens.firstObject.frame);
      vui_the_pointer.warp(CGPointMake(NSMidX(r), top - NSMidY(r)));
      vui_the_pointer.associate(false);
      [NSCursor hide];
      w->warped = 1;
    } else {
      vui_the_pointer.warp(w->pointer);
      // After the warp: this also ends the quarter of a second in which a warp mutes the mouse.
      vui_the_pointer.associate(true);
      [NSCursor unhide];
    }
    vui_event e = vui_event_of(w, VUI_POINTER_LOCK);
    e.a = w->locked;
    vui_push(e);
    vui_wake(NULL);
    return w->locked;
  }
}

void vui_mouse_delta(vui_window *w, NSEvent *e) {
  if (w->warped) {
    // The first movement after a warp holds the warp's own way.
    w->warped = 0;
    return;
  }
  vui_event ev = vui_event_of(w, VUI_MOUSE_DELTA);
  ev.x = e.deltaX;
  ev.y = e.deltaY;
  CGEventRef c = e.CGEvent;
  double rx = c ? CGEventGetDoubleValueField(c, kCGEventUnacceleratedPointerMovementX) : 0;
  double ry = c ? CGEventGetDoubleValueField(c, kCGEventUnacceleratedPointerMovementY) : 0;
  // A device that gives none (a remote screen's) gets the other.
  BOOL raw = rx != 0 || ry != 0;
  ev.z = raw ? rx : ev.x;
  ev.w = raw ? ry : ev.y;
  ev.c = vui_mods(e.modifierFlags);
  vui_push(ev);
  vui_wake(NULL);
}
