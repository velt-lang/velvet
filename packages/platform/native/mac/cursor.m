// The pointer's shapes, by CSS's names.
#import "mac.h"

static const struct {
  const char *name;
  const char *cursor;
} names[] = {
    {"pointer", "pointingHandCursor"},     {"text", "IBeamCursor"},
    {"crosshair", "crosshairCursor"},      {"grab", "openHandCursor"},
    {"grabbing", "closedHandCursor"},      {"ew-resize", "resizeLeftRightCursor"},
    {"ns-resize", "resizeUpDownCursor"},   {"not-allowed", "operationNotAllowedCursor"},
    {"copy", "dragCopyCursor"},            {"context-menu", "contextualMenuCursor"},
};

NSCursor *vui_cursor_of(const char *name) {
  // (macOS 15 has them. `@available` would ask for that, but doesn't link in a release: docs/velt-gaps.md.)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunguarded-availability-new"
  if ([NSCursor respondsToSelector:@selector(frameResizeCursorFromPosition:inDirections:)]) {
    if (!strcmp(name, "nwse-resize") || !strcmp(name, "nesw-resize")) {
      return [NSCursor frameResizeCursorFromPosition:name[1] == 'w' ? NSCursorFrameResizePositionTopLeft
                                                                    : NSCursorFrameResizePositionTopRight
                                        inDirections:NSCursorFrameResizeDirectionsAll];
    }
  }
#pragma clang diagnostic pop
  for (unsigned i = 0; i < sizeof names / sizeof *names; i++) {
    if (!strcmp(name, names[i].name)) {
      return [NSCursor performSelector:NSSelectorFromString(@(names[i].cursor))];
    }
  }
  return NSCursor.arrowCursor;
}

int32_t vui_test_solid(vui_window *w, double x, double y) { return vui_solid_at(w, x, y); }
const char *vui_test_cursor(vui_window *w) {
  @autoreleasepool {
    NSCursor *c = w->view->cursor;
    for (unsigned i = 0; i < sizeof names / sizeof *names; i++) {
      if (c == vui_cursor_of(names[i].name)) {
        return names[i].name;
      }
    }
    return !c || c == NSCursor.arrowCursor ? "default" : "another";
  }
}
