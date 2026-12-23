// Files that somebody drags over a window and lets go there, from the Finder or any other program.
#import "mac.h"

@implementation VuiView (Drop)
- (void)tell:(int32_t)what paths:(NSString *)paths {
  dropping = what == VUI_DROP_OVER;
  vui_event e = vui_event_of(w, VUI_DROP);
  e.b = what;
  e.x = drop.x;
  e.y = drop.y;
  e.text = paths ? vui_copy_of(paths) : NULL;
  vui_push(e);
  vui_wake(NULL);
}
- (void)left {
  if (dropping && w) {
    [self tell:VUI_DROP_LEAVE paths:nil];
  }
}
// Whether the window takes them there. Files only, no web address, and only from who lets them be copied.
- (NSDragOperation)over:(id<NSDraggingInfo>)d {
  NSPoint p = [self convertPoint:d.draggingLocation fromView:nil];
  NSDictionary *files = @{NSPasteboardURLReadingFileURLsOnlyKey : @YES};
  if (!w || !vui_solid_at(w, p.x, p.y) || !(d.draggingSourceOperationMask & NSDragOperationCopy) ||
      ![d.draggingPasteboard canReadObjectForClasses:@[ NSURL.class ] options:files]) {
    [self left];
    return NSDragOperationNone;
  }
  // AppKit asks again and again while they are held still.
  if (!dropping || !NSEqualPoints(p, drop)) {
    drop = p;
    [self tell:VUI_DROP_OVER paths:nil];
  }
  return NSDragOperationCopy;
}
- (NSDragOperation)draggingEntered:(id<NSDraggingInfo>)d { return [self over:d]; }
- (NSDragOperation)draggingUpdated:(id<NSDraggingInfo>)d { return [self over:d]; }
- (void)draggingExited:(id<NSDraggingInfo>)d { [self left]; }
- (BOOL)prepareForDragOperation:(id<NSDraggingInfo>)d { return YES; }
- (BOOL)performDragOperation:(id<NSDraggingInfo>)d {
  if ([self over:d] == NSDragOperationNone) {
    return NO;
  }
  NSMutableString *paths = [NSMutableString string];
  NSDictionary *files = @{NSPasteboardURLReadingFileURLsOnlyKey : @YES};
  for (NSURL *url in [d.draggingPasteboard readObjectsForClasses:@[ NSURL.class ] options:files]) {
    // A file's own number in place of its path is what the Finder may give.
    NSString *path = url.filePathURL.path;
    if (path && [path rangeOfString:@"\n"].location == NSNotFound) {
      [paths appendFormat:@"%@\n", path];
    }
  }
  if (!paths.length) {
    [self left];
    return NO;
  }
  [self tell:VUI_DROP_FILES paths:paths];
  return YES;
}
@end

void vui_window_take_files(vui_window *w, int32_t on) {
  @autoreleasepool {
    if (on) {
      [w->view registerForDraggedTypes:@[ NSPasteboardTypeFileURL ]];
    } else {
      [w->view unregisterDraggedTypes];
      [w->view left];
    }
  }
}

// --- Tests: what AppKit would hand over, with a pasteboard of its own.

@interface VuiDrag : NSObject {
 @public
  NSPoint at;
  NSPasteboard *board;
}
@end
@implementation VuiDrag
- (NSPoint)draggingLocation { return at; }
- (NSPasteboard *)draggingPasteboard { return board; }
- (NSDragOperation)draggingSourceOperationMask { return NSDragOperationCopy | NSDragOperationGeneric; }
@end

void vui_test_drop(vui_window *w, int32_t what, double x, double y, const char *paths) {
  @autoreleasepool {
    if (!w->view.registeredDraggedTypes.count) {
      return; // AppKit asks no such view
    }
    VuiDrag *d = [[[VuiDrag alloc] init] autorelease];
    d->at = [w->view convertPoint:NSMakePoint(x, y) toView:nil];
    d->board = [NSPasteboard pasteboardWithUniqueName];
    NSMutableArray *urls = [NSMutableArray array];
    for (NSString *p in [vui_string(paths) componentsSeparatedByString:@"\n"]) {
      if (p.length) {
        [urls addObject:[p hasPrefix:@"/"] ? [NSURL fileURLWithPath:p] : [NSURL URLWithString:p]];
      }
    }
    [d->board writeObjects:urls];
    id<NSDraggingInfo> info = (id<NSDraggingInfo>)d;
    if (what == VUI_DROP_LEAVE) {
      [w->view draggingExited:info];
    } else if (what == VUI_DROP_OVER) {
      [w->view draggingUpdated:info];
    } else {
      [w->view performDragOperation:info];
    }
    [d->board releaseGlobally];
  }
}
