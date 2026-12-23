// The application and its loop: NSApplication's own, with a run loop source in the common modes
// that calls the turn. The common modes hold live resizing and menu tracking too, where a loop
// that polled events itself would stand still.
#import "mac.h"

static int running;
static int in_turn;
// A turn was asked for during a turn (AppKit ran its loop inside a call the program made).
static int missed;
static vui_turn turn_fn;
static void *turn_context;
// Written before the loop runs and kept for the process's life: `vui_wake` reads it on any thread.
static CFRunLoopSourceRef source;

static void perform(void *info) {
  (void)info;
  vui_turn_now();
}

void vui_turn_now(void) {
  if (in_turn) {
    missed = 1;
    return;
  }
  if (!turn_fn) {
    return;
  }
  in_turn = 1;
  @autoreleasepool {
    turn_fn(turn_context);
  }
  in_turn = 0;
  if (missed) {
    missed = 0;
    vui_wake(NULL);
  }
}

double vui_now(void) { return CACurrentMediaTime(); }

// Tests: what they say it is; -1: the user's own setting.
static int played = -1;
int32_t vui_main_modifier(void) { return 8; }
int32_t vui_draws_title_buttons(void) { return 1; }
int32_t vui_less_motion(void) {
  return played >= 0 ? played : NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion;
}
void vui_test_less_motion(int32_t on) {
  played = on;
  [NSWorkspace.sharedWorkspace.notificationCenter
      postNotificationName:NSWorkspaceAccessibilityDisplayOptionsDidChangeNotification
                    object:nil];
}

@interface VuiAppDelegate : NSObject <NSApplicationDelegate>
@end
@implementation VuiAppDelegate
- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication *)app {
  // Cmd-Q asks every window to close: the program decides, as for the close button.
  for (NSWindow *w in app.windows) {
    if ([w.delegate isKindOfClass:[VuiWindowDelegate class]]) {
      [w performClose:nil];
    }
  }
  return NSTerminateCancel;
}
- (void)displayOptionsChanged:(NSNotification *)n {
  static int last = -1;
  int now = vui_less_motion();
  // Other options come this way too (contrast, transparency).
  if (now == last) return;
  last = now;
  for (NSWindow *w in NSApp.windows) {
    if ([w.delegate isKindOfClass:[VuiWindowDelegate class]]) {
      vui_event e = vui_event_of(((VuiWindowDelegate *)w.delegate)->w, VUI_LESS_MOTION);
      e.a = now;
      vui_push(e);
    }
  }
  vui_wake(NULL);
}
- (BOOL)applicationSupportsSecureRestorableState:(NSApplication *)app {
  return YES;
}
@end

static void make_menu(void) {
  NSMenu *bar = [[NSMenu alloc] init];
  NSMenuItem *item = [[NSMenuItem alloc] init];
  [bar addItem:item];
  NSMenu *menu = [[NSMenu alloc] init];
  NSString *quit = [@"Quit " stringByAppendingString:NSProcessInfo.processInfo.processName];
  [menu addItemWithTitle:quit action:@selector(terminate:) keyEquivalent:@"q"];
  item.submenu = menu;
  NSApp.mainMenu = bar;
  [menu release];
  [item release];
  [bar release];
}

int32_t vui_begin(void) {
  if (running) {
    return 1;
  }
  running = 1;
  vui_test_ghosts(0);
  played = -1;
  vui_no_menu();
  @autoreleasepool {
    [NSApplication sharedApplication];
    if (!source) {
      CFRunLoopSourceContext context = {0};
      context.perform = perform;
      source = CFRunLoopSourceCreate(NULL, 0, &context);
      CFRunLoopAddSource(CFRunLoopGetMain(), source, kCFRunLoopCommonModes);
      NSApp.delegate = [[VuiAppDelegate alloc] init];
      [NSWorkspace.sharedWorkspace.notificationCenter
          addObserver:NSApp.delegate
             selector:@selector(displayOptionsChanged:)
                 name:NSWorkspaceAccessibilityDisplayOptionsDidChangeNotification
               object:nil];
      [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
      make_menu();
      vui_watch_releases();
      vui_watch_interruptions();
    }
    // What an earlier app left unread is not this one's.
    while (vui_next_event().kind != VUI_NONE) {
    }
    vui_dropped();
  }
  return 0;
}

void vui_end(void) {
  vui_pads_stop();
  running = 0;
}

void vui_run(vui_turn turn, void *context) {
  turn_fn = turn;
  turn_context = context;
  @autoreleasepool {
    vui_wake(NULL);
    [NSApp run];
  }
  turn_fn = NULL;
  turn_context = NULL;
}

void vui_stop(void) {
  @autoreleasepool {
    [NSApp stop:nil];
    // `stop:` takes effect after the next event, so give it one.
    NSEvent *e = [NSEvent otherEventWithType:NSEventTypeApplicationDefined
                                    location:NSZeroPoint
                               modifierFlags:0
                                   timestamp:0
                                windowNumber:0
                                     context:nil
                                     subtype:0
                                       data1:0
                                       data2:0];
    [NSApp postEvent:e atStart:YES];
  }
}

void vui_wake(void *context) {
  (void)context;
  CFRunLoopSourceSignal(source);
  CFRunLoopWakeUp(CFRunLoopGetMain());
}

void *vui_wake_fn(void) { return (void *)vui_wake; }
