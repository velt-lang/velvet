// A window's place, size limits, visibility, focus, maximising and full screen; the screens.
#import "mac.h"

#include "../phone.h"

// AppKit counts from the main display's bottom left corner, up; the package from its top left, down.
double vui_main_height(void) {
  NSArray<NSScreen *> *all = NSScreen.screens;
  return all.count ? NSMaxY(all[0].frame) : 0;
}

double vui_window_x(vui_window *w) { return NSMinX(w->window.frame); }
double vui_window_y(vui_window *w) { return vui_main_height() - NSMaxY(w->window.frame); }

static void push_place(vui_window *w) {
  w->x = vui_window_x(w);
  w->y = vui_window_y(w);
  vui_event e = vui_event_of(w, VUI_MOVE);
  e.x = w->x;
  e.y = w->y;
  e.a = vui_own(w);
  vui_push(e);
  vui_wake(NULL);
}
void vui_moved(vui_window *w) {
  if (vui_window_x(w) != w->x || vui_window_y(w) != w->y) {
    push_place(w);
  }
}

int32_t vui_own(vui_window *w) { return !(w->full || w->changing || w->maximised || w->zooming); }

static int close_to(NSRect a, NSRect b) {
  return fabs(NSMinX(a) - NSMinX(b)) < 1 && fabs(NSMinY(a) - NSMinY(b)) < 1 && fabs(NSWidth(a) - NSWidth(b)) < 1 &&
         fabs(NSHeight(a) - NSHeight(b)) < 1;
}
void vui_look_zoomed(vui_window *w, int ended) {
  if (w->full || w->changing || (!ended && (w->zooming ? !close_to(w->window.frame, w->goal) : w->resizing))) {
    return; // on its way
  }
  int came = w->zooming, on = w->window.zoomed;
  w->zooming = 0;
  if (came || on != w->maximised) {
    w->want_max = on;
  }
  if (on != w->maximised) {
    w->maximised = on;
    vui_event e = vui_event_of(w, VUI_MAXIMISED);
    e.a = on;
    vui_push(e);
  } else if (!came) {
    return;
  }
  if (!on) {
    // What was told on the way wasn't its own yet.
    vui_push_size(w);
    push_place(w);
  }
  vui_wake(NULL);
}
// `zoom:` goes there or back, whichever it is.
static void zoom_as_wanted(vui_window *w) {
  if (w->want_max == w->maximised || w->full || w->changing || w->zooming) {
    return;
  }
  if (w->window.zoomed != w->want_max) {
    [w->window zoom:nil];
  }
  // Else it comes there by and by, and the delegate hears of it.
  vui_look_zoomed(w, !w->zooming);
}
void vui_window_set_maximised(vui_window *w, int32_t on) {
  @autoreleasepool {
    w->want_max = !!on;
    vui_settle(w);
  }
}

void vui_frame_around(int32_t title_bar, double sides[4]) {
  @autoreleasepool {
    NSRect content = NSMakeRect(0, 0, 100, 100);
    NSRect all = [NSWindow frameRectForContentRect:content styleMask:vui_style_of(title_bar)];
    sides[0] = -NSMinX(all);
    sides[1] = NSMaxY(all) - 100;
    sides[2] = NSMaxX(all) - 100;
    sides[3] = -NSMinY(all);
  }
}

int32_t vui_screens(vui_screen *all, int32_t most) {
  @autoreleasepool {
    int32_t n = vui_played_screens(all, most);
    if (n >= 0) {
      return n;
    }
    n = 0;
    for (NSScreen *screen in NSScreen.screens) { // the main one is the first
      NSRect r = screen.visibleFrame;
      if (n < most) {
        all[n] = (vui_screen){NSMinX(r), vui_main_height() - NSMaxY(r), NSWidth(r), NSHeight(r), 1};
      }
      n++;
    }
    return n;
  }
}

void vui_window_set_position(vui_window *w, double x, double y) {
  @autoreleasepool {
    [w->window setFrameTopLeftPoint:NSMakePoint(x, vui_main_height() - y)];
  }
}

void vui_window_set_size(vui_window *w, double width, double height) {
  @autoreleasepool {
    NSSize min = w->window.contentMinSize;
    NSRect old = w->window.frame;
    NSRect content = NSMakeRect(0, 0, MAX(width, min.width), MAX(height, min.height));
    NSRect r = [w->window frameRectForContentRect:content];
    // The top left corner stays.
    r.origin = NSMakePoint(NSMinX(old), NSMaxY(old) - r.size.height);
    [w->window setFrame:r display:YES];
  }
}

void vui_window_set_min_size(vui_window *w, double width, double height) {
  @autoreleasepool {
    w->window.contentMinSize = NSMakeSize(width, height);
    NSSize now = w->view.bounds.size;
    if (now.width < width || now.height < height) {
      vui_window_set_size(w, now.width, now.height);
    }
  }
}

void vui_window_focus(vui_window *w) {
  @autoreleasepool {
    vui_window_set_visible(w, 1);
    w->asked++;
    [w->window makeKeyAndOrderFront:nil];
    if (!w->ghost) {
      [NSApp activate];
    }
  }
}

int32_t vui_window_visible(vui_window *w) { return w->window.visible && !vui_is_paused(w); }
void vui_os_paused(vui_window *w) { (void)w; }
void vui_window_set_visible(vui_window *w, int32_t visible) {
  @autoreleasepool {
    w->hide = !visible;
    if (visible) {
      if (w->window.miniaturized) {
        [w->window deminiaturize:nil];
      }
      zoom_as_wanted(w); // before it is seen
      [w->window orderFront:nil];
    } else if (w->full || w->changing) {
      // A window hidden in full screen would leave its empty space behind.
      w->want_full = 0;
    } else {
      [w->window orderOut:nil];
    }
    vui_settle(w);
  }
}

// `performMiniaturize` would ask the title bar's button, which a window without a bar has hidden.
void vui_window_minimise(vui_window *w) {
  @autoreleasepool {
    if (w->window.visible && !w->full && !w->changing) {
      [w->window miniaturize:nil];
    }
  }
}

// Full screen takes AppKit a second or so each way, and it ignores what is asked meanwhile: what is
// wanted is kept, and seen to once it is done.
void vui_settle(vui_window *w) {
  if (w->changing) {
    return;
  }
  if (w->hide && !w->full) {
    [w->window orderOut:nil];
  } else if (w->want_full != w->full && w->window.visible) {
    [w->window toggleFullScreen:nil];
  } else if (w->window.visible) {
    zoom_as_wanted(w);
  }
}
void vui_window_set_full_screen(vui_window *w, int32_t on) {
  @autoreleasepool {
    w->want_full = on;
    vui_settle(w);
  }
}
void vui_full_screen_starts(vui_window *w, int on) {
  if (w->want_full == w->full) {
    // The user's doing, by the green button.
    w->want_full = on;
  }
  w->changing = 1;
}
void vui_full_screen_ends(vui_window *w, int on) {
  w->changing = 0;
  vui_look_again();
  if (on == w->full) {
    // It failed: asking again would fail again. A window that is to hide still does.
    w->want_full = on;
    vui_settle(w);
    return;
  }
  w->full = on;
  vui_look_zoomed(w, 0); // before the end is told: is its size its own?
  vui_event e = vui_event_of(w, VUI_FULL_SCREEN);
  e.a = on;
  vui_push(e);
  vui_wake(NULL);
  vui_settle(w);
}

void vui_window_drag(vui_window *w) {
  @autoreleasepool {
    NSEvent *press = w->view->press;
    if (!press) {
      return;
    }
    // Outside the turn: AppKit may keep the thread until the button is up.
    NSWindow *window = w->window;
    CFRunLoopPerformBlock(CFRunLoopGetMain(), kCFRunLoopCommonModes, ^{
      [window performWindowDragWithEvent:press];
    });
    CFRunLoopWakeUp(CFRunLoopGetMain());
  }
}

int32_t vui_window_has_title_bar(vui_window *w) {
  @autoreleasepool {
    return ![w->window standardWindowButton:NSWindowCloseButton].hidden;
  }
}
void vui_window_set_title_parts(vui_window *w, const double *buttons, const double *captions, int32_t count) {
  (void)w, (void)buttons, (void)captions, (void)count; // AppKit draws and minds its own
}
void vui_window_title_buttons(vui_window *w, double room[3]) {
  @autoreleasepool {
    room[0] = room[1] = room[2] = 0;
    NSWindow *window = w->window;
    // The ordinary bar is above the content, and in full screen AppKit has the buttons in a window of its own.
    if (!(window.styleMask & NSWindowStyleMaskFullSizeContentView) || w->full) return;
    NSRect all = NSZeroRect;
    NSWindowButton which[] = {NSWindowCloseButton, NSWindowMiniaturizeButton, NSWindowZoomButton};
    for (int i = 0; i < 3; i++) {
      NSButton *button = [window standardWindowButton:which[i]];
      if (button && !button.hidden) all = NSUnionRect(all, [w->view convertRect:button.bounds fromView:button]);
    }
    if (NSIsEmptyRect(all)) return;
    double wide = NSWidth(w->view.bounds);
    if (NSMidX(all) < wide / 2) room[0] = NSMinX(all) + NSMaxX(all);
    else room[1] = 2 * wide - NSMinX(all) - NSMaxX(all);
    room[2] = NSHeight(w->view.bounds) - NSHeight(window.contentLayoutRect);
  }
}
