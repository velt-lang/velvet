// What native/common wants of a system (common.h), and the rest of vui.h that is the system's: the loop, what the user wants of all apps,
// the clipboard, links out, the settings' folder. And what the keyboard asks of a field, answered by native/common/ime.c.
#import "ios.h"

#include <stdlib.h>
#include <string.h>

#include "../link.h"
#include "../phone.h"
#include "../phone/windows.h"

// --- The loop. It is the system's, and never comes back: an app of iOS doesn't end itself.

void vui_run(vui_turn turn, void *context) {
  vui_turn_begin(turn, context);
  host_run();
}
// (The program runs already, as it is its `main` that called `vui_run`; and what is due in it wakes us by itself.)
void vui_program_begin(void) {}
void vui_program_end(void) {}
int32_t vui_os_begin(void) {
  return 1;
}

// --- The clipboard. The system shows the user who reads it, and asks first if they didn't paste just now by its own menu or keys (text.m's `paste:`).

static void set_clipboard(const char *text) {
  @autoreleasepool {
    UIPasteboard.generalPasteboard.string = [NSString stringWithUTF8String:text] ?: @"";
  }
}
static void ask_clipboard(vui_window *w) {
  @autoreleasepool {
    vui_told_clipboard(w->on, UIPasteboard.generalPasteboard.string.UTF8String);
  }
}
const vui_system *vui_os_system(void) {
  vui_phone_windows.set_clipboard = set_clipboard;
  vui_phone_windows.ask_clipboard = ask_clipboard;
  return &vui_phone_windows;
}

// --- The user's wishes. view.m tells when one changes.

int32_t vui_os_less_motion(void) {
  return UIAccessibilityIsReduceMotionEnabled();
}
int32_t vui_os_dark(void) {
  UITraitCollection *t = host_view.window ? host_view.traitCollection : UIScreen.mainScreen.traitCollection;
  return t.userInterfaceStyle == UIUserInterfaceStyleDark;
}
int32_t vui_os_accent(void) {
  return -1; // the user has none for all apps
}
// How much larger the system makes its own running text (the body style, 17 points as a rule) for this user.
double vui_os_text_scale(void) {
  UITraitCollection *t = host_view.window ? host_view.traitCollection : UIScreen.mainScreen.traitCollection;
  return [[UIFontMetrics metricsForTextStyle:UIFontTextStyleBody] scaledValueForValue:17 compatibleWithTraitCollection:t] / 17;
}

int32_t vui_link_out(const char *url) {
  @autoreleasepool {
    NSString *text = [NSString stringWithUTF8String:url];
    NSURL *address = text ? [NSURL URLWithString:text] : nil;
    if (!address) return 0;
    [UIApplication.sharedApplication openURL:address options:@{} completionHandler:nil];
    return 1;
  }
}
// (As on a Mac, and it is the app's own.)
const char *vui_settings_folder(void) {
  static char *kept;
  free(kept);
  @autoreleasepool {
    const char *path = NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory, NSUserDomainMask, YES).firstObject.fileSystemRepresentation;
    kept = path ? strdup(path) : NULL;
  }
  return kept;
}

// --- Not there yet: what a screen reader hears (UIAccessibility) and gamepads (GameController). What is to be said aloud is.

void vui_os_heard(vui_window *w, int32_t what) {
  (void)w, (void)what;
}
void vui_window_heard(vui_window *w, const void *bytes, int64_t length) {
  (void)w, (void)bytes, (void)length;
}
void vui_window_announce(vui_window *w, const char *text, int32_t urgent) {
  (void)w;
  @autoreleasepool {
    NSDictionary *how = @{UIAccessibilitySpeechAttributeQueueAnnouncement : @(!urgent)};
    NSAttributedString *said = [[[NSAttributedString alloc] initWithString:[NSString stringWithUTF8String:text] ?: @"" attributes:how] autorelease];
    UIAccessibilityPostNotification(UIAccessibilityAnnouncementNotification, said);
  }
}
void vui_os_pads_start(void) {}
void vui_os_pads_stop(void) {}
int32_t vui_os_pad_rumble(int32_t pad, double strong, double weak, double seconds) {
  (void)pad, (void)strong, (void)weak, (void)seconds;
  return 0;
}
