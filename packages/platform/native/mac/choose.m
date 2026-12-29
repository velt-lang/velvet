// The system's dialog in which the user chooses files or a folder: an NSOpenPanel, as a sheet of the window.
#import "../chosen.h"
#import "mac.h"

// One that is open. The panel's answer may come after the window went: it comes here, not to the window.
@interface VuiChoice : NSObject {
 @public
  vui_window *w; // NULL: it has closed, and nobody is told
  NSOpenPanel *panel; // nil: a ghost's, which nobody sees
}
@end
@implementation VuiChoice
- (void)dealloc {
  [panel release];
  [super dealloc];
}
- (void)ended:(NSModalResponse)how {
  if (!w) {
    return;
  }
  vui_window *to = w;
  w = NULL;
  [to->choice autorelease];
  to->choice = nil;
  NSArray<NSURL *> *urls = how == NSModalResponseOK ? panel.URLs : @[];
  NSMutableData *paths = [NSMutableData data];
  for (NSURL *url in urls) {
    const char *path = url.filePathURL.path.UTF8String; // NULL: it is no file
    [paths appendBytes:&path length:sizeof path];
  }
  vui_push_chosen(to, how == NSModalResponseOK ? VUI_CHOSEN_PATHS : VUI_CHOSEN_NONE, paths.bytes, (int64_t)urls.count);
}
@end

static NSOpenPanel *panel_of(int32_t flags, const char *title, const char *from) {
  NSOpenPanel *p = [NSOpenPanel openPanel];
  p.canChooseDirectories = p.canCreateDirectories = (flags & VUI_CHOOSE_FOLDER) != 0;
  p.canChooseFiles = !p.canChooseDirectories;
  p.allowsMultipleSelection = (flags & VUI_CHOOSE_MANY) != 0;
  if (*title) {
    p.message = vui_string(title);
  }
  if (*from) {
    p.directoryURL = [NSURL fileURLWithPath:vui_string(from) isDirectory:YES];
  }
  return p;
}

int32_t vui_window_choose(vui_window *w, int32_t flags, const char *title, const char *from) {
  @autoreleasepool {
    if (w->choice) {
      [((VuiChoice *)w->choice)->panel makeKeyAndOrderFront:nil];
      return 0;
    }
    VuiChoice *choice = w->choice = [[VuiChoice alloc] init];
    choice->w = w;
    if (w->ghost) {
      return 1;
    }
    NSOpenPanel *p = choice->panel = [panel_of(flags, title, from) retain];
    void (^ended)(NSModalResponse) = ^(NSModalResponse how) {
      [choice ended:how];
    };
    // A sheet would bring a window back that is hidden or minimised.
    if (w->window.visible) {
      [p beginSheetModalForWindow:w->window completionHandler:ended];
    } else {
      [p beginWithCompletionHandler:ended];
    }
    return 1;
  }
}
void vui_choose_closed(vui_window *w) {
  VuiChoice *choice = w->choice;
  if (!choice) {
    return;
  }
  w->choice = nil;
  choice->w = NULL;
  [choice->panel cancel:nil];
  [choice autorelease];
}

int32_t vui_test_choose(vui_window *w, int32_t chosen, const char *marked) {
  VuiChoice *choice = w->choice;
  if (!w->ghost || !choice) {
    return 0;
  }
  w->choice = nil;
  [choice release];
  vui_push_chosen_marked(w, chosen, marked);
  return 1;
}
