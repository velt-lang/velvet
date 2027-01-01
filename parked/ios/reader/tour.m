// parked/ios/reader: a tour of an app the way a screen reader takes it, put into the app from outside (DYLD_INSERT_LIBRARIES in the simulator). It
// asks the view what UIKit's helpers ask (`accessibilityElements`, and of each its label, value, traits and frame), reads the gallery's first
// page, opens the page of switches by activating its row, and presses a switch: never a finger, never a place on the screen. VoiceOver
// itself is not in it: that it speaks is tried on a device.
// Each step waits for what it needs, with a deadline. The last line: "reader: <n> steps, <f> failed".
#import <UIKit/UIKit.h>

static const double DEADLINE = 15;
static int steps, failures;

static UIView *view(void) {
  for (UIScene *s in UIApplication.sharedApplication.connectedScenes)
    if ([s isKindOfClass:UIWindowScene.class]) return ((UIWindowScene *)s).windows.firstObject.rootViewController.view;
  return nil;
}
static NSArray *heard(void) { return view().accessibilityElements ?: @[]; }
static NSString *kinds(UIAccessibilityTraits t) {
  NSMutableArray *all = [NSMutableArray array];
  if (t & UIAccessibilityTraitHeader) [all addObject:@"heading"];
  if (t & UIAccessibilityTraitToggleButton) [all addObject:@"toggle"];
  else if (t & UIAccessibilityTraitButton) [all addObject:@"button"];
  if (t & UIAccessibilityTraitStaticText) [all addObject:@"text"];
  if (t & UIAccessibilityTraitAdjustable) [all addObject:@"adjustable"];
  if (t & UIAccessibilityTraitSelected) [all addObject:@"selected"];
  if (t & UIAccessibilityTraitNotEnabled) [all addObject:@"dimmed"];
  return [all componentsJoinedByString:@" "];
}
static void say(NSString *title) {
  NSArray *all = heard();
  fprintf(stderr, "reader: -- %s: %d to stop at\n", title.UTF8String, (int)all.count);
  for (NSObject *e in all)
    fprintf(stderr, "reader:    [%s] %s%s%s\n", kinds(e.accessibilityTraits).UTF8String, (e.accessibilityLabel ?: @"").UTF8String,
            e.accessibilityValue ? " = " : "", (e.accessibilityValue ?: @"").UTF8String);
}
static NSObject *called(NSString *label, UIAccessibilityTraits with) {
  for (NSObject *e in heard())
    if ([e.accessibilityLabel isEqualToString:label] && (e.accessibilityTraits & with) == with) return e;
  return nil;
}
static void check(BOOL good, NSString *what) {
  steps++;
  if (!good) failures++;
  fprintf(stderr, "reader: %s: %s\n", good ? "ok" : "FAILED", what.UTF8String);
}
static void end(void) {
  fprintf(stderr, "reader: %d steps, %d failed\n", steps, failures);
}
// `then` as soon as `is` holds; after the deadline the step failed, and the tour ends.
static void when(NSString *what, BOOL (^is)(void), void (^then)(void)) {
  NSDate *began = NSDate.date;
  __block void (^look)(void);
  look = ^{
    if (is()) {
      check(YES, what);
      look = nil;
      then();
    } else if (-began.timeIntervalSinceNow > DEADLINE) {
      check(NO, what);
      say(@"what is heard instead");
      look = nil;
      end();
    } else {
      dispatch_after(dispatch_time(DISPATCH_TIME_NOW, NSEC_PER_SEC / 10), dispatch_get_main_queue(), look);
    }
  };
  look();
}

static void on_the_screen(NSObject *e, NSString *what) {
  CGRect f = e.accessibilityFrame, screen = view().window.windowScene.screen.bounds;
  check(f.size.width >= 20 && f.size.height >= 20 && CGRectContainsRect(screen, f), [what stringByAppendingString:@" lies on the screen, and is large enough to find"]);
}

static void the_switch(void) {
  NSObject *s = called(@"Bluetooth", UIAccessibilityTraitToggleButton);
  NSString *before = s.accessibilityValue;
  on_the_screen(s, @"the switch");
  check([before isEqualToString:@"0"], @"the switch is off, said as the system's own says it");
  NSArray *list = heard();
  check([s accessibilityActivate], @"the switch takes the reader's press");
  when(@"the switch is on after it", ^BOOL { return [called(@"Bluetooth", UIAccessibilityTraitToggleButton).accessibilityValue isEqualToString:@"1"]; }, ^{
    // (The app tells of the change a moment later; only then the view reads its list anew, and that is when an element could be lost.)
    when(@"the view read its list anew for the change", ^BOOL { return heard() != list; }, ^{
      check(called(@"Bluetooth", UIAccessibilityTraitToggleButton) == s, @"it is the same element as before the press, so a reader stays on it");
      say(@"after the press");
      end();
    });
  });
}
static void the_page(void) {
  NSObject *row = called(@"Checkbox, Switch", 0);
  on_the_screen(row, @"the row");
  check([row accessibilityActivate], @"the row of the switches' page takes the reader's press");
  when(@"the page of switches is heard", ^BOOL { return called(@"Bluetooth", UIAccessibilityTraitToggleButton) != nil; }, ^{
    say(@"the page of switches");
    check(called(@"Button", 0) == nil, @"and the list of pages is heard no more");
    the_switch();
  });
}
__attribute__((constructor)) static void begin(void) {
  dispatch_async(dispatch_get_main_queue(), ^{
    when(@"the first page is heard", ^BOOL { return called(@"Checkbox, Switch", 0) != nil; }, ^{
      say(@"the first page");
      check(called(@"Velvet Kit", UIAccessibilityTraitHeader) != nil || called(@"Velvet Kit", UIAccessibilityTraitStaticText) != nil, @"its title is heard");
      check(heard().count >= 14, @"with a stop for every page");
      the_page();
    });
  });
}
