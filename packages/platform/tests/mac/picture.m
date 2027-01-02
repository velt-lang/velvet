// platform (internal): what a picture is told of its time by native/mac/window.m, with a display's link that says what this test wants: no display
// has to be on, and one that is held to fewer pictures than it could show is had without such a display. mac.test.velt builds and runs it.
#import "../../native/mac/window.m"

/** A display of 120 Hz that shows 60 a second: `duration` is how long a picture could be there at the most pictures, not how long it is. */
@interface Held : NSObject
@property BOOL paused;
@end
@implementation Held
- (double)timestamp { return 100; }
- (double)targetTimestamp { return 100 + 1 / 60.0; }
- (double)duration { return 1 / 120.0; }
@end

static double time_told, interval_told;

@interface Told : VuiView
@end
@implementation Told
- (void)frameAt:(double)time every:(double)interval {
  time_told = time;
  interval_told = interval;
}
@end

int main(void) {
  @autoreleasepool {
    Held *link = [[Held new] autorelease];
    [[[Told new] autorelease] frame:(CADisplayLink *)link];
    if (!link.paused) printf("the link goes on by itself\n");
    if (fabs(time_told - 100 - 1 / 60.0) > 1e-9) printf("shown at %f\n", time_told);
    if (fabs(interval_told - 1 / 60.0) > 1e-9) printf("the next one %f s later, not 1/60\n", interval_told);
  }
  return 0;
}
