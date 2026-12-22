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
  for (int i = 0; i < VUI_BUTTONS; i++) {
    if (w->buttons[i] && !(still >> i & 1)) {
      button_up(w, i);
    }
  }
}

void vui_keyboard(vui_window *w, int gained) {
  if (gained) {
    keyed = w;
  } else {
    // Whatever goes up from now on, another app may be told of it and not we.
    vui_window_lock_pointer(w, 0);
    for (int i = 0; i < 256; i++) {
      if (w->keys[i]) {
        key_up(w, i, 0);
      }
    }
    // A button that is really down stays the window's until it is up, wherever the pointer goes. A
    // ghost's never is.
    vui_buttons_up(w, w->ghost ? 0 : NSEvent.pressedMouseButtons);
    if (keyed == w) {
      vui_pads_silent();
      keyed = nil;
    }
  }
  vui_event e = vui_event_of(w, VUI_FOCUS);
  e.a = gained;
  vui_push(e);
  if (gained) {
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
int32_t vui_window_lock_pointer(vui_window *w, int32_t on) {
  @autoreleasepool {
    if (w->locked == !!on || (on && keyed != w)) {
      return w->locked;
    }
    w->locked = !!on;
    if (w->ghost) {
      w->locks += on ? 1 : -1;
    } else if (on) {
      CGEventRef now = CGEventCreate(NULL);
      w->pointer = CGEventGetLocation(now);
      CFRelease(now);
      // In the middle: a click must not land in another app's window, nor on the title bar.
      NSRect r = [w->view convertRect:w->view.bounds toView:nil];
      r = [w->window convertRectToScreen:r];
      double top = NSMaxY(NSScreen.screens.firstObject.frame);
      CGWarpMouseCursorPosition(CGPointMake(NSMidX(r), top - NSMidY(r)));
      CGAssociateMouseAndMouseCursorPosition(false);
      [NSCursor hide];
      w->warped = 1;
    } else {
      CGWarpMouseCursorPosition(w->pointer);
      // After the warp: this also ends the quarter of a second in which a warp mutes the mouse.
      CGAssociateMouseAndMouseCursorPosition(true);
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
