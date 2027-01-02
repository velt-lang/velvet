// How far the keyboard on the screen reaches in.
//
// By its notices, not by UIKeyboardLayoutGuide: they say where it will be and how long it takes in one go, before it moves. The guide
// has the end at once too, but not the time, and is a constraint that has to be laid out to be read. What the guide can do beyond that
// (following a finger that pulls the keyboard down) needs a scroll view of UIKit's, and we have none.
#import "ios.h"

@implementation PhoneKeyboard {
  PhoneView *view; // not held: it holds this
  CGRect frame;    // on the screen, as last told
  id<UICoordinateSpace> space;
  CGFloat height;
  CGSize size; // the view's, when `again` last came
  BOOL turning; // that was a moment ago
}
- (instancetype)initWithView:(PhoneView *)v {
  if (!(self = [super init])) return nil;
  view = v;
  frame = CGRectNull;
  NSNotificationCenter *all = NSNotificationCenter.defaultCenter;
  [all addObserver:self selector:@selector(moves:) name:UIKeyboardWillChangeFrameNotification object:nil];
  [all addObserver:self selector:@selector(moves:) name:UIKeyboardWillHideNotification object:nil];
  return self;
}
- (void)stop {
  [NSObject cancelPreviousPerformRequestsWithTarget:self];
  [NSNotificationCenter.defaultCenter removeObserver:self];
  view = nil;
}
- (void)dealloc {
  [NSNotificationCenter.defaultCenter removeObserver:self];
  [space release];
  [super dealloc];
}

- (void)moves:(NSNotification *)n {
  BOOL goes = [n.name isEqualToString:UIKeyboardWillHideNotification];
  frame = goes ? CGRectNull : [n.userInfo[UIKeyboardFrameEndUserInfoKey] CGRectValue];
  // (From iOS 16.1 on the notice says on which screen that is.)
  UIScreen *screen = [n.object isKindOfClass:[UIScreen class]] ? n.object : view.window.windowScene.screen;
  [space release];
  space = [screen.coordinateSpace retain];
  if ([self askew]) return [self wait];
  // (`late` looks again, if nothing comes that says more.)
  if (turning && [self covers] == 0) return;
  turning = NO;
  [NSObject cancelPreviousPerformRequestsWithTarget:self];
  [self tell:[n.userInfo[UIKeyboardAnimationDurationUserInfoKey] doubleValue]];
}
// Turned or resized, the keyboard's old place means nothing in the new size, and as the phone turns the system says "gone" and, a tenth of a
// second later, "there". Told as they come, that is two layouts for nothing. So after a new size a "gone" waits for what follows it. (An
// iPad's window may be resized without any notice.)
- (void)again {
  if (CGSizeEqualToSize(size, view.bounds.size)) return;
  size = view.bounds.size;
  if (!height && CGRectIsNull(frame)) return;
  [self wait];
}
- (void)wait {
  turning = YES;
  [NSObject cancelPreviousPerformRequestsWithTarget:self];
  [self performSelector:@selector(late) withObject:nil afterDelay:0.25 inModes:@[ NSRunLoopCommonModes ]];
}
// The system is turning the window just now: a place on the screen is none in the view then, neither the old nor the new one.
- (BOOL)askew {
  if (!view.window || CGRectIsNull(frame)) return NO;
  CGSize at = [view convertRect:frame fromCoordinateSpace:space].size;
  return fabs(at.width - frame.size.width) > 1 || fabs(at.height - frame.size.height) > 1;
}
- (void)late {
  turning = NO;
  [self tell:0];
}
// How much of the view it covers from the bottom.
- (CGFloat)covers {
  if (!view.window || CGRectIsNull(frame) || frame.size.height <= 0) return 0;
  CGRect at = [view convertRect:frame fromCoordinateSpace:space], all = view.bounds;
  // An iPad's small one floats, and a split one stands in the middle: they cover nothing for good, and the user moves them away.
  BOOL stands = CGRectGetMaxY(at) >= CGRectGetMaxY(all) - 1 && at.size.width >= all.size.width - 1;
  return stands ? fmax(0, CGRectGetMaxY(all) - fmax(CGRectGetMinY(at), 0)) : 0;
}
- (void)tell:(double)seconds {
  CGFloat now = [self covers];
  if (!view.window || now == height) return;
  height = now;
  [view next:vui_host_keyboard(view.number, now, seconds)];
}
@end
