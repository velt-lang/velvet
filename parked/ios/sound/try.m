// A trial of sound/device.m behind packages/sound's own output.c, all of it silent: the device gets zeros (VSND_SILENT). It opens, takes sound at our
// rate, comes back after a call and after the end of the system's sound service (told here as the system tells them), and is let go of.
// Each step is a line in the file that TRY_SAYS names, and on stderr; the app then ends itself.
#import <AVFAudio/AVFAudio.h>
#import <UIKit/UIKit.h>

#include "../../../packages/sound/native/device.h"

static FILE *says;
static int failed;
static void step(const char *what, int ok, double number) {
  char line[200];
  snprintf(line, sizeof line, "%s %s (%g)\n", ok ? "ok" : "FAILED", what, number);
  failed += !ok;
  fputs(line, stderr);
  if (says) fputs(line, says), fflush(says);
}
// Whether the device takes the sound within 10 seconds (`wanted` 1), or takes none any more (0). Gives how long that took, below 0: not at all.
static double until(vsnd_mixer *m, int wanted) {
  const int64_t from = vsnd_now();
  while (vsnd_now() - from < 10000000000) {
    if (vsnd_heard(m) == wanted) return (double)(vsnd_now() - from) / 1e9;
    usleep(500);
  }
  return -1;
}
static void lost(vsnd_mixer *m, NSNotificationName name, const char *what) {
  dispatch_sync(dispatch_get_main_queue(), ^{
    [NSNotificationCenter.defaultCenter postNotificationName:name object:AVAudioSession.sharedInstance userInfo:nil];
  });
  step(what, until(m, 0) >= 0, 0);
  double t = until(m, 1);
  step("and a new one takes the sound", t >= 0, t);
}
static void try(void) {
  vsnd_mixer *m = vsnd_mixer_new(4);
  vsnd_start_output(m, VSND_SILENT, 0);
  double t = until(m, 1);
  step("the device takes the sound after s", t >= 0, t);
  const int64_t frames = vsnd_time(m), from = vsnd_now();
  usleep(3000000);
  const double rate = (double)(vsnd_time(m) - frames) / ((double)(vsnd_now() - from) / 1e9);
  step("frames a second, of 48000", rate > 47000 && rate < 49000, rate);
  step("heard so many s later", vsnd_latency(m) > 0 && vsnd_latency(m) < 0.5, vsnd_latency(m));
  step("the session's rate", AVAudioSession.sharedInstance.sampleRate > 0, AVAudioSession.sharedInstance.sampleRate);
  lost(m, AVAudioSessionInterruptionNotification, "a call takes the device away");
  lost(m, AVAudioSessionMediaServicesWereResetNotification, "the system's sound service ends");
  vsnd_stop_output(m);
  step("nothing takes it after the end", !vsnd_heard(m), 0);
  vsnd_mixer_free(m);
  // (The output's thread closes the device by and by, and would run into what is freed if it were not held.)
  usleep(500000);
  step("TRIED, and failed were", !failed, failed);
  exit(failed != 0);
}

@interface Trial : UIResponder <UIApplicationDelegate>
@end
@implementation Trial
- (BOOL)application:(UIApplication *)app didFinishLaunchingWithOptions:(NSDictionary *)options {
  const char *file = getenv("TRY_SAYS");
  if (file) says = fopen(file, "w");
  dispatch_async(dispatch_get_global_queue(QOS_CLASS_DEFAULT, 0), ^{ try(); });
  return YES;
}
@end
// (An app of today's iOS has a scene, also one that shows nothing.)
@interface TrialScene : UIResponder <UIWindowSceneDelegate>
@property(nonatomic, retain) UIWindow *window;
@end
@implementation TrialScene
- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session options:(UISceneConnectionOptions *)options {
  self.window = [[[UIWindow alloc] initWithWindowScene:(UIWindowScene *)scene] autorelease];
  self.window.rootViewController = [[UIViewController new] autorelease];
  [self.window makeKeyAndVisible];
}
@end
int main(int count, char **words) {
  @autoreleasepool {
    return UIApplicationMain(count, words, nil, @"Trial");
  }
}
