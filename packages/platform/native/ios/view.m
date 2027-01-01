// The one view: its layer is what is drawn on, its display link asks for pictures while there is something new, and fingers and keys come to it.
#import "ios.h"

#import <QuartzCore/QuartzCore.h>

#include "../vui.h"

@implementation PhoneView {
  CADisplayLink *link;
  NSTimer *timer; // the app's next turn
  PhoneKeyboard *keyboard;
  PhoneReader *reader;
  CGSize size;
  CGFloat scale;
  UIEdgeInsets edges;
  int32_t how; // a VUI_HOST_…, as the app was told
  BOOL drawable; // the app was given the surface
}
+ (Class)layerClass {
  return [CAMetalLayer class];
}

- (instancetype)initWithFrame:(CGRect)frame {
  if (!(self = [super initWithFrame:frame])) return nil;
  self.multipleTouchEnabled = YES;
  self.opaque = YES;
  self.backgroundColor = UIColor.blackColor;
  _text = [[PhoneText alloc] initWithView:self];
  [self addSubview:_text];
  [self registerForTraitChanges:@[ UITraitUserInterfaceStyle.class, UITraitPreferredContentSizeCategory.class ] withTarget:self action:@selector(wishes)];
  return self;
}
- (void)dealloc {
  [_text stop];
  [_text release];
  [super dealloc];
}

// The link, the timer and the keyboard's notices hold the view, so they go when it leaves its window.
- (void)didMoveToWindow {
  [super didMoveToWindow];
  if (!self.window) {
    [link invalidate];
    link = nil;
    [timer invalidate];
    timer = nil;
    [NSNotificationCenter.defaultCenter removeObserver:self];
    [keyboard stop];
    [keyboard release];
    keyboard = nil;
    [reader stop];
    [reader release];
    reader = nil;
    if (drawable) vui_host_surface(self.number, NULL, 0, 0, 1, (double[4]){0});
    drawable = NO;
    return;
  }
  if (link) return;
  link = [CADisplayLink displayLinkWithTarget:self selector:@selector(picture:)];
  link.paused = YES;
  [link addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
  keyboard = [[PhoneKeyboard alloc] initWithView:self];
  reader = [[PhoneReader alloc] initWithView:self];
  [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(wishes) name:UIAccessibilityReduceMotionStatusDidChangeNotification object:nil];
  [self setNeedsLayout];
}

- (void)wishes {
  [self next:vui_host_wishes()];
}

// As fast as the display goes, and never below two thirds of it while something moves, as Apple advises: 80 to 120, 60 to 60.
- (void)rate {
  float most = (float)self.window.windowScene.screen.maximumFramesPerSecond;
  link.preferredFrameRateRange = CAFrameRateRangeMake(most > 60 ? most * 2 / 3 : most, most, most);
}

- (void)next:(vui_next)n {
  [timer invalidate];
  timer = nil;
  // (Behind another app nothing is due: the process stands still soon, and what is due then comes with the next turn in front.)
  if (n.due >= 0 && how != VUI_HOST_BEHIND) {
    timer = [NSTimer timerWithTimeInterval:n.due target:self selector:@selector(turn:) userInfo:nil repeats:NO];
    [NSRunLoop.mainRunLoop addTimer:timer forMode:NSRunLoopCommonModes];
  }
  // No app of iOS ends itself: one whose program is over stays as it stands, and the log says so, once.
  static BOOL over;
  if (n.wants & VUI_WANTS_END && !over) {
    over = YES;
    vui_host_fault("velvet: the app's program is over, without an error; the app stays open, as none of iOS ends itself");
  }
  link.paused = !(n.wants & VUI_WANTS_PICTURE && how != VUI_HOST_BEHIND && drawable);
  if (n.wants & VUI_WANTS_TEXT) [_text told];
  if (n.wants & VUI_WANTS_HEARD) [reader changed];
  // (The system calls back while the focus changes: that is why the app only wants it, and it is done here, after its turn.)
  BOOL typing = (n.wants & VUI_WANTS_KEYBOARD) != 0;
  if (typing != _text.isFirstResponder && how == VUI_HOST_FRONT) {
    if (typing) [_text becomeFirstResponder];
    else [_text resignFirstResponder];
  }
}
- (void)turn:(NSTimer *)t {
  timer = nil;
  [self next:vui_host_turn()];
}
- (void)picture:(CADisplayLink *)l {
  if (how == VUI_HOST_BEHIND || !drawable) return;
  @autoreleasepool {
    [self next:vui_host_picture(self.number, l.targetTimestamp, l.targetTimestamp - l.timestamp)];
  }
}

// --- Its size and edges. Behind another app the system turns the view and gives it other sizes, for the pictures in its list of apps: the app
// hears nothing of that, as it may draw nothing. What holds when it is in front again is told then.

- (void)layoutSubviews {
  [super layoutSubviews];
  [self measure];
}
- (void)safeAreaInsetsDidChange {
  [super safeAreaInsetsDidChange];
  // (With a new size it comes before that: one layout tells both.)
  [self setNeedsLayout];
}
- (void)measure {
  if (!self.window || how == VUI_HOST_BEHIND || self.bounds.size.width < 1 || self.bounds.size.height < 1) return;
  CGFloat now = self.window.windowScene.screen.nativeScale;
  if (!drawable || !CGSizeEqualToSize(self.bounds.size, size) || now != scale || !UIEdgeInsetsEqualToEdgeInsets(edges, self.safeAreaInsets)) {
    size = self.bounds.size;
    scale = now;
    edges = self.safeAreaInsets;
    self.layer.contentsScale = scale;
    drawable = YES;
    [self rate];
    [self next:vui_host_surface(self.number, self.layer, size.width, size.height, scale,
                                (double[4]){edges.top, edges.right, edges.bottom, edges.left})];
  }
  [keyboard again];
}

- (void)front:(int32_t)now {
  if (now == how) return;
  int32_t was = how;
  how = now;
  if (now == VUI_HOST_BEHIND) {
    // Nothing of ours comes after this: no picture, no turn.
    link.paused = YES;
    [timer invalidate];
    timer = nil;
    vui_host_front(self.number, now);
    return;
  }
  // (The app hears that it is seen before it gets its size: what it draws then is shown.)
  [self next:vui_host_front(self.number, now)];
  if (was != VUI_HOST_BEHIND) return;
  [self next:vui_host_turn()]; // what fell due behind
  [self measure];
}

// --- What a screen reader hears: the view itself is nothing to stop at, its nodes are (heard.m).

- (BOOL)isAccessibilityElement {
  return NO;
}
- (NSArray *)accessibilityElements {
  return [reader elements];
}

// --- Fingers. A UITouch is the same object from its beginning to its end.

- (void)fingers:(NSSet<UITouch *> *)touches what:(int32_t)what event:(UIEvent *)event {
  vui_finger some[64];
  int32_t n = 0, mods = host_mods(event.modifierFlags);
  for (UITouch *t in touches) {
    // All that the display measured since the last picture, not only the newest.
    NSArray<UITouch *> *all = what == VUI_TOUCH_MOVE ? [event coalescedTouchesForTouch:t] : nil;
    for (UITouch *one in all.count ? all : @[ t ]) {
      if (n == sizeof some / sizeof *some) {
        [self next:vui_host_fingers(self.number, some, n, mods)];
        n = 0;
      }
      CGPoint at = [one preciseLocationInView:self];
      some[n++] = (vui_finger){(int64_t)(intptr_t)t, what, at.x, at.y, 2 * one.majorRadius, one.timestamp};
    }
  }
  if (n) [self next:vui_host_fingers(self.number, some, n, mods)];
}
- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
  // The person is at the app. Its sound, which is not this package's, hears it so (packages/sound, native/ios/session.m): what
  // headphones pulled out silenced sounds again.
  [NSNotificationCenter.defaultCenter postNotificationName:@"velvet.person.back" object:nil];
  [self fingers:touches what:VUI_TOUCH_BEGIN event:event];
}
- (void)touchesMoved:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
  [self fingers:touches what:VUI_TOUCH_MOVE event:event];
}
- (void)touchesEnded:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
  [self fingers:touches what:VUI_TOUCH_END event:event];
}
- (void)touchesCancelled:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
  [self fingers:touches what:VUI_TOUCH_CANCEL event:event];
}

// --- Keys of a keyboard with keys: here without a field, and in a field after it had its say (text.m hands them on). One that is held down
// makes no repeats: iOS gives those as text alone.

- (BOOL)canBecomeFirstResponder {
  return YES;
}
- (void)keys:(NSSet<UIPress *> *)presses action:(int32_t)action {
  for (UIPress *p in presses) {
    int32_t key = p.key ? host_key(p.key.keyCode) : 0;
    if (!key) continue;
    int32_t mods = host_mods(p.key.modifierFlags);
    // (In a field the system makes text of it itself, which text.m tells: there host.c leaves this text out.)
    const char *text = action ? p.key.characters.UTF8String : NULL;
    [self next:vui_host_key(self.number, key, action, mods, (int32_t)p.key.keyCode, text)];
  }
}
- (void)pressesBegan:(NSSet<UIPress *> *)presses withEvent:(UIPressesEvent *)event {
  [self keys:presses action:1];
}
- (void)pressesEnded:(NSSet<UIPress *> *)presses withEvent:(UIPressesEvent *)event {
  [self keys:presses action:0];
}
- (void)pressesCancelled:(NSSet<UIPress *> *)presses withEvent:(UIPressesEvent *)event {
  [self keys:presses action:0];
}
@end
