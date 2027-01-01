// How far the keyboard on the screen reaches in.
//
// By its notices, not by UIKeyboardLayoutGuide: they say where it will be and how long it takes in one go, before it moves. The guide
// has the end at once too, but not the time, and is a constraint that has to be laid out to be read. What the guide can do beyond that
// (following a finger that pulls the keyboard down) needs a scroll view of UIKit's, and we have none.
#import "host.h"

@implementation PhoneKeyboard {
  PhoneView *view; // not held: it holds this
  CGRect frame;    // on the screen, as last told
  id<UICoordinateSpace> space;
  CGFloat height;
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
  [self tell:[n.userInfo[UIKeyboardAnimationDurationUserInfoKey] doubleValue]];
}
- (void)again {
  [self tell:0];
}
- (void)tell:(double)seconds {
  if (!view.window) return;
  CGFloat now = 0;
  if (!CGRectIsNull(frame) && frame.size.height > 0) {
    CGRect at = [view convertRect:frame fromCoordinateSpace:space], all = view.bounds;
    // An iPad's small one floats, and a split one stands in the middle: they cover nothing for good, and the user moves them away.
    BOOL stands = CGRectGetMaxY(at) >= CGRectGetMaxY(all) - 1 && at.size.width >= all.size.width - 1;
    if (stands) now = fmax(0, CGRectGetMaxY(all) - fmax(CGRectGetMinY(at), 0));
  }
  if (now == height) return;
  height = now;
  [view next:vui_host_keyboard(view.number, now, seconds)];
}
@end
