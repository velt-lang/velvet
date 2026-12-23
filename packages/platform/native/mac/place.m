// A window's place, size limits, visibility, focus and full screen.
#import "mac.h"

// AppKit counts from the main display's bottom left corner, up; the package from its top left, down.
static double main_height(void) {
  NSArray<NSScreen *> *all = NSScreen.screens;
  return all.count ? NSMaxY(all[0].frame) : 0;
}

double vui_window_x(vui_window *w) { return NSMinX(w->window.frame); }
double vui_window_y(vui_window *w) { return main_height() - NSMaxY(w->window.frame); }

void vui_moved(vui_window *w) {
  double x = vui_window_x(w), y = vui_window_y(w);
  if (x == w->x && y == w->y) {
    return;
  }
  w->x = x;
  w->y = y;
  vui_event e = vui_event_of(w, VUI_MOVE);
  e.x = x;
  e.y = y;
  vui_push(e);
  vui_wake(NULL);
}

void vui_window_set_position(vui_window *w, double x, double y) {
  @autoreleasepool {
    [w->window setFrameTopLeftPoint:NSMakePoint(x, main_height() - y)];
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

int32_t vui_window_visible(vui_window *w) { return w->window.visible; }
void vui_window_set_visible(vui_window *w, int32_t visible) {
  @autoreleasepool {
    w->hide = !visible;
    if (visible) {
      if (w->window.miniaturized) {
        [w->window deminiaturize:nil];
      }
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
double vui_window_title_bar_height(vui_window *w) {
  @autoreleasepool {
    // With no title bar AppKit still counts one, unseen.
    BOOL none = [w->window standardWindowButton:NSWindowCloseButton].hidden;
    return none ? 0 : NSHeight(w->view.bounds) - NSHeight(w->window.contentLayoutRect);
  }
}
