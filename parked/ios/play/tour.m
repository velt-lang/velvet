// parked/ios/play: a tour through the host without a finger on the glass, with PLAY_TOUR=1. Each step does what the system would do, by the same methods, waits
// until what must come of it is so, and fails after 10 seconds. Going behind and coming back the script
// does from outside, when "WAITS for …" comes; at "SHOT …" it takes a picture.
#import "../../../packages/platform/native/ios/ios.h"

#include "../../../packages/platform/native/vui.h"
#include "play.h"

#include <setjmp.h>
#include <signal.h>
#include <unistd.h>

// An error of the app's own, as the program tells it (`vui_failed`): the line that goes to the log, and whether the process was ended for
// it. The tour has to live on, so it takes the end back, which no app does.
static sigjmp_buf lived;
static void ended(int signal) { siglongjmp(lived, signal); }
static BOOL fails_as_told(void) {
  int said[2], kept = dup(STDERR_FILENO);
  if (pipe(said)) return NO;
  dup2(said[1], STDERR_FILENO);
  void (*before)(int) = signal(SIGABRT, ended);
  int end = sigsetjmp(lived, 1);
  if (!end) vui_failed("Error: the tour's own");
  signal(SIGABRT, before);
  fflush(stderr);
  dup2(kept, STDERR_FILENO);
  close(kept), close(said[1]);
  char line[200] = "";
  ssize_t n = read(said[0], line, sizeof line - 1);
  close(said[0]);
  return end == SIGABRT && n > 0 && !strncmp(line, "velvet: the app failed: Error: the tour's own\n", 46);
}

// A finger that the program itself puts down.
@interface PlayedTouch : UITouch {
 @public
  CGPoint at;
}
@end
@implementation PlayedTouch
- (CGPoint)preciseLocationInView:(UIView *)v {
  return at;
}
- (CGFloat)majorRadius {
  return 10;
}
- (NSTimeInterval)timestamp {
  return CACurrentMediaTime();
}
@end

// A key of a real keyboard, the same way.
@interface PlayedKey : UIKey
@end
@implementation PlayedKey
- (UIKeyboardHIDUsage)keyCode {
  return UIKeyboardHIDUsageKeyboardLeftArrow;
}
- (UIKeyModifierFlags)modifierFlags {
  return 0;
}
- (NSString *)characters {
  return UIKeyInputLeftArrow;
}
@end
@interface PlayedPress : UIPress
@end
@implementation PlayedPress
- (UIKey *)key {
  return [[[PlayedKey alloc] init] autorelease];
}
@end

typedef struct {
  const char *name;
  void (^does)(void);
  BOOL (^holds)(void);
} step;

static PhoneView *v;
static PhoneText *t;
static long mark;
static double since;
static int failures;
static double stood; // the keyboard, before a step
// How far what was told is from what UIKit's guide says.
static double guide_gap_now(void) { return fabs((v.bounds.size.height - CGRectGetMinY(v.keyboardLayoutGuide.layoutFrame)) - play.keyboard); }
// The script takes a picture, and then says so by a file.
static BOOL pictured(void) {
  NSString *f = [@(getenv("PLAY_SAYS") ?: "") stringByAppendingString:@".shot"];
  return [NSFileManager.defaultManager removeItemAtPath:f error:NULL];
}
static BOOL text_is(NSString *s) { return [@(play_shown()) isEqualToString:s] && [[t textInRange:[t textRangeFromPosition:t.beginningOfDocument toPosition:t.endOfDocument]] isEqualToString:s]; }
static void woken(void) { play.wake(play.wake_context); }
static void turn(UIInterfaceOrientationMask way) {
  UIWindowSceneGeometryPreferencesIOS *p = [[[UIWindowSceneGeometryPreferencesIOS alloc] initWithInterfaceOrientations:way] autorelease];
  [v.window.windowScene requestGeometryUpdateWithPreferences:p errorHandler:^(NSError *e) { play_say(e.description.UTF8String); }];
}

static const step *steps(size_t *count) {
  static step all[64];
  size_t n = 0;
  const BOOL pad = UIDevice.currentDevice.userInterfaceIdiom == UIUserInterfaceIdiomPad;
#define STEP(name, does, holds) \
  all[n++] = (step){name, [^{ does; } copy], [^BOOL { return holds; } copy]}
  // (A tour that was broken off may have left the phone on its side.)
  if (!pad) STEP("upright", turn(UIInterfaceOrientationMaskPortrait), play.width > 0 && play.width < play.height);
  STEP("in front, with a size and edges, drawn", , play.front == 2 && play.width > 0 && play.edges[0] > 0 && play.pictures > 0);
  STEP("the program knows which copy was packed", , !strcmp(vui_app_variant(), "tour") && !vui_app_variant_wrong());
  STEP("and what the app said yes to", , !strcmp(vui_app_allows(), "camera photos"));
  STEP("and that it was built for this system", , vui_built_for() == VUI_FOR_IOS);
  // (The user's setting for all apps, put on this window alone as the system allows an app to try itself.)
  STEP("the user wants text larger, and the program hears how much", v.window.traitOverrides.preferredContentSizeCategory = UIContentSizeCategoryAccessibilityLarge,
       play.scale > 1.5 && fabs(play.scale - vui_text_scale()) < 0.001);
  STEP("the largest that the system has", mark = (NSInteger)(play.scale * 1000); v.window.traitOverrides.preferredContentSizeCategory = UIContentSizeCategoryAccessibilityExtraExtraExtraLarge,
       play.scale * 1000 > mark + 500 && play.scale <= 3.5 && fabs(play.scale - vui_text_scale()) < 0.001);
  STEP("and the smallest", v.window.traitOverrides.preferredContentSizeCategory = UIContentSizeCategoryExtraSmall, play.scale < 1 && play.scale >= 0.5);
  STEP("and as usual again", v.window.traitOverrides.preferredContentSizeCategory = UIContentSizeCategoryLarge, play.scale == 1 && vui_text_scale() == 1);
  STEP("the user wants more contrast, and the program hears it", v.window.traitOverrides.accessibilityContrast = UIAccessibilityContrastHigh, play.contrast == 1 && vui_more_contrast());
  STEP("and no longer", v.window.traitOverrides.accessibilityContrast = UIAccessibilityContrastNormal, play.contrast == 0 && !vui_more_contrast());
  STEP("it rests: no picture for a second", , ({
    if (mark != play.pictures) mark = play.pictures, since = CACurrentMediaTime();
    CACurrentMediaTime() - since > 1;
  }));
  STEP("moving, pictures come", play.moving = 1; mark = play.pictures; woken(), play.pictures > mark + 60);
  STEP("and rest again", play.moving = 0, ({
    if (mark != play.pictures) mark = play.pictures, since = CACurrentMediaTime();
    CACurrentMediaTime() - since > 1;
  }));
  STEP("a finger on the field brings the keyboard",
       PlayedTouch *f = [[[PlayedTouch alloc] init] autorelease]; f->at = CGPointMake(play.width / 2, play.height - play.edges[2] - 40);
       NSSet *s = [NSSet setWithObject:f]; UIEvent *e = [[[UIEvent alloc] init] autorelease];
       [v touchesBegan:s withEvent:e]; [v touchesEnded:s withEvent:e], play.focused && t.isFirstResponder && play.keyboard > play.edges[2]);
  STEP("SHOT keyboard", , pictured());
  STEP("its height is the guide's", , guide_gap_now() < 1);
  STEP("letters", [t insertText:@"a"]; [t insertText:@"é"], text_is(@"aé"));
  STEP("an emoji of several units goes as one", [t insertText:@"👩‍👩‍👧"]; [t deleteBackward], text_is(@"aé"));
  STEP("composing", [t setMarkedText:@"に" selectedRange:NSMakeRange(1, 0)]; [t setMarkedText:@"日本" selectedRange:NSMakeRange(2, 0)],
       text_is(@"aé日本") && t.markedTextRange && [t offsetFromPosition:t.markedTextRange.start toPosition:t.markedTextRange.end] == 2);
  STEP("SHOT composing", , pictured());
  STEP("settled", [t unmarkText], text_is(@"aé日本") && !t.markedTextRange);
  STEP("composed and given up", [t setMarkedText:@"x" selectedRange:NSMakeRange(1, 0)]; [t setMarkedText:@"" selectedRange:NSMakeRange(0, 0)],
       text_is(@"aé日本") && !t.markedTextRange);
  static BOOL settled;
  STEP("the system moves the caret out of what is composed, which stays as typed", [t setMarkedText:@"に" selectedRange:NSMakeRange(1, 0)];
       t.selectedTextRange = [t textRangeFromPosition:t.beginningOfDocument toPosition:t.beginningOfDocument]; settled = !t.markedTextRange;
       t.selectedTextRange = [t textRangeFromPosition:t.endOfDocument toPosition:t.endOfDocument]; [t deleteBackward], settled && text_is(@"aé日本"));
  STEP("the system moves the caret, and types there",
       t.selectedTextRange = [t textRangeFromPosition:t.beginningOfDocument toPosition:t.beginningOfDocument]; [t insertText:@"b"], text_is(@"baé日本"));
  STEP("the app takes no more than 5", play.most = 5; t.selectedTextRange = [t textRangeFromPosition:t.endOfDocument toPosition:t.endOfDocument];
       [t insertText:@"zz"], text_is(@"baé日本"));
  STEP("the app sets another text", play.most = 0; play_text("one two"); woken(), text_is(@"one two"));
  STEP("return is a command", [t insertText:@"\n"], play.edit == VUI_EDIT_NEWLINE && text_is(@"one two"));
  STEP("select all, from the menu", [t selectAll:nil], [t offsetFromPosition:t.selectedTextRange.start toPosition:t.selectedTextRange.end] == 7);
  STEP("an arrow of a real keyboard is one command", play.edits = 0; NSSet *p = [NSSet setWithObject:[[[PlayedPress alloc] init] autorelease]];
       UIPressesEvent *e = [[[UIPressesEvent alloc] init] autorelease]; [t pressesBegan:p withEvent:e]; [t pressesEnded:p withEvent:e],
       play.key == 263 && play.edit == VUI_EDIT_LEFT && play.edits == 1);
  STEP("a secret stays the app's, also what is typed of it", stood = play.keyboard; play.secret = 1; play_text("ab"); woken(), t.isSecureTextEntry);
  STEP("typed into it", [t insertText:@"c"], [@(play_shown()) isEqualToString:@"abc"] && t.hasText && [[t textInRange:[t textRangeFromPosition:t.beginningOfDocument toPosition:t.endOfDocument]] isEqualToString:@""]);
  STEP("deleting in a secret is a command", play.edit = 0; [t deleteBackward], play.edit == VUI_EDIT_DELETE_BACK);
  // (A phone's keys for numbers are lower than those for letters, so there the height says that they came.)
  STEP("a field of numbers", play.secret = 0; play.kind = VUI_KIND_NUMBER; play_text("12"); woken(),
       t.keyboardType == UIKeyboardTypeDecimalPad && play.keyboard > 0 && (pad || play.keyboard < stood));
  // (iPadOS 26 and later let no app turn the screen; there the window gets another size, with no notice of the keyboard's.)
  if (pad) {
    STEP("a smaller window", play.heights = 0; stood = play.keyboard; v.window.frame = CGRectMake(0, 0, 600, v.window.bounds.size.height - 100), play.width == 600);
  } else {
    STEP("turned, with the keyboard", play.heights = 0; turn(UIInterfaceOrientationMaskLandscapeRight), play.width > play.height);
  }
  // (The guide isn't told of such a window: it keeps to what was. The window's lower edge went up by 100, the keyboard stands where it stood.)
  if (pad) STEP("the keyboard covers as much less", , fabs(stood - 100 - play.keyboard) < 1);
  else STEP("the keyboard's new height is the guide's", , play.keyboard > 0 && play.heights > 0 && guide_gap_now() < 1);
  // (54: play.c's field stands 16 above the edge, is 44 high, and its caret begins 6 below its top.)
  STEP("the caret's place is the one it has now", , fabs([t convertRect:[t caretRectForPosition:t.endOfDocument] toView:v].origin.y - (play.height - fmax(play.edges[2], play.keyboard) - 54)) < 1);
  STEP("and was told once", since = CACurrentMediaTime(), CACurrentMediaTime() - since > 0.5 && play.heights == 1);
  // (As it comes on a slow phone: the notice is there before the window stands still.)
  STEP("a notice while the window turns is not believed", play.heights = 0; since = CACurrentMediaTime(); UIWindow *o = v.window;
       CGRect f = [v convertRect:v.keyboardLayoutGuide.layoutFrame toCoordinateSpace:o.windowScene.screen.coordinateSpace]; o.transform = CGAffineTransformMakeRotation(0.4);
       [NSNotificationCenter.defaultCenter postNotificationName:UIKeyboardWillChangeFrameNotification object:o.windowScene.screen userInfo:@{UIKeyboardFrameEndUserInfoKey: @(f)}];
       o.transform = CGAffineTransformIdentity, CACurrentMediaTime() - since > 0.5 && play.heights == 0);
  STEP("SHOT turned", , pictured());
  STEP("the keyboard goes", play_focus(0); woken(), play.keyboard == 0 && !t.isFirstResponder);
  if (pad) STEP("its old size", v.window.frame = v.window.windowScene.screen.bounds, play.width > 600);
  else STEP("turned back", turn(UIInterfaceOrientationMaskPortrait), play.width < play.height);
  // (UIKit's own, as the simulator's menu does it: for a program to try itself with, never in an app.)
  STEP("short of memory", [UIApplication.sharedApplication performSelector:NSSelectorFromString(@"_performMemoryWarning")], play.memory > 0); // (the system may say so by itself as well)
  STEP("WAITS for behind", , play.front == 0);
  STEP("WAITS for front", mark = play.pictures, play.front == 2 && play.pictures > mark);
  // (From outside the system first asks the user whether it may. An app's own link it opens at once.)
  STEP("a link", [UIApplication.sharedApplication openURL:[NSURL URLWithString:@"velvetplay://page?id=1"] options:@{} completionHandler:nil], play.linked == 1);
  STEP("SHOT link", , pictured());
  static BOOL fell;
  STEP("an error of the app's own is a line in the log and the process's end", fell = fails_as_told(), fell);
#undef STEP
  *count = n;
  return all;
}

static void run(size_t at, int tries, BOOL done) {
  size_t count;
  static const step *all;
  if (!all) all = steps(&count), since = CACurrentMediaTime();
  static size_t n;
  if (!n) n = count;
  if (at == n) {
    play_say([NSString stringWithFormat:@"TOUR over, %d failed, %d calls in calls", failures, play.nested].UTF8String);
    return;
  }
  if (!done) {
    play_say([NSString stringWithFormat:@"step %s", all[at].name].UTF8String);
    all[at].does();
  }
  BOOL well = all[at].holds(), waits = !strncmp(all[at].name, "WAITS", 5) || !strncmp(all[at].name, "SHOT", 4);
  if (!well && tries < (waits ? 600 : 200)) {
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 50 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{ run(at, tries + 1, YES); });
    return;
  }
  failures += !well;
  play_say([NSString stringWithFormat:@"%@ %s", well ? @"ok" : @"FAILED", all[at].name].UTF8String);
  dispatch_async(dispatch_get_main_queue(), ^{ run(at + 1, 0, NO); });
}

__attribute__((constructor)) static void begin(void) {
  if (!getenv("PLAY_TOUR")) return;
  [NSNotificationCenter.defaultCenter addObserverForName:UISceneDidActivateNotification object:nil queue:nil usingBlock:^(NSNotification *_) {
    if (v) return;
    v = host_view, t = v.text;
    dispatch_async(dispatch_get_main_queue(), ^{ run(0, 0, NO); });
  }];
}
