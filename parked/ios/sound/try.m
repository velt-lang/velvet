// A trial of packages/sound's iOS device and session behind its own output.c, all of it silent: the device gets zeros (VSND_SILENT). It opens and takes
// sound at our rate; it rests and comes back as the system tells of a call, of the app going behind and of headphones pulled out (told here as the
// system tells them, by its own notifications), gives the session back while it rests, and is let go of.
// Each step is a line in the file that TRY_SAYS names, and on stderr; the app then ends itself.
#import <AVFAudio/AVFAudio.h>
#import <UIKit/UIKit.h>
#import <objc/runtime.h>
#include <stdatomic.h>

#include "../../../packages/sound/native/device.h"

static FILE *says;
static int failed;
static atomic_int given, taken; // how often the session was given back, and made ours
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
static int counted(atomic_int *what, int more_than) {
  const int64_t from = vsnd_now();
  while (vsnd_now() - from < 10000000000 && atomic_load(what) <= more_than) usleep(500);
  return atomic_load(what) > more_than;
}
// The session itself says nothing of being made ours or given back that a program could hear in the simulator: its two calls are counted.
@implementation AVAudioSession (Counted)
- (BOOL)counted_setActive:(BOOL)on error:(NSError **)e {
  if (on) atomic_fetch_add(&taken, 1);
  return [self counted_setActive:on error:e];
}
- (BOOL)counted_setActive:(BOOL)on withOptions:(AVAudioSessionSetActiveOptions)how error:(NSError **)e {
  if (!on && (how & AVAudioSessionSetActiveOptionNotifyOthersOnDeactivation)) atomic_fetch_add(&given, 1);
  return [self counted_setActive:on withOptions:how error:e];
}
@end
static void counts(void) {
  Class c = AVAudioSession.class;
  method_exchangeImplementations(class_getInstanceMethod(c, @selector(setActive:error:)), class_getInstanceMethod(c, @selector(counted_setActive:error:)));
  method_exchangeImplementations(class_getInstanceMethod(c, @selector(setActive:withOptions:error:)),
                                 class_getInstanceMethod(c, @selector(counted_setActive:withOptions:error:)));
}
static void told(NSNotificationName name, NSDictionary *with) {
  dispatch_sync(dispatch_get_main_queue(), ^{
    [NSNotificationCenter.defaultCenter postNotificationName:name object:nil userInfo:with];
  });
}
// A step of one of the rests, named with it.
static void of(const char *rest, const char *what, int ok, double number) {
  char line[200];
  snprintf(line, sizeof line, "%s: %s", rest, what);
  step(line, ok, number);
}
// The system says `began`: the device goes, the session is given back and the mixer's time stands. Then `ended`: a device takes the sound again.
static void rests(vsnd_mixer *m, const char *what, NSNotificationName began, NSDictionary *with, NSNotificationName ended, NSDictionary *with_end) {
  const int before = atomic_load(&given);
  told(began, with);
  of(what, "no device takes the sound", until(m, 0) >= 0, 0);
  of(what, "the session is given back, once", counted(&given, before) && atomic_load(&given) == before + 1, atomic_load(&given));
  // (That nothing happens has no moment to wait for: three tenths of a second are looked at, in which a device would take 14400 frames.)
  const int64_t stood = vsnd_time(m), from = vsnd_now();
  const int64_t looked = getenv("TRY_LONG") ? atoll(getenv("TRY_LONG")) * 1000000000 : 300000000; // (TRY_LONG: so many seconds instead)
  while (vsnd_now() - from < looked && vsnd_time(m) == stood) usleep(500);
  of(what, "the mixer's time stands, frames", vsnd_time(m) == stood, (double)(vsnd_time(m) - stood));
  const int again = atomic_load(&taken);
  told(ended, with_end);
  const int64_t back = vsnd_now();
  double t = until(m, 1);
  // What rested is not skipped: no more went by than the time since.
  const int64_t went = vsnd_time(m) - stood, most = (vsnd_now() - back) * 48 / 1000000 + 4800;
  char line[120];
  snprintf(line, sizeof line, "after %s one takes it again, the session ours", ended.UTF8String);
  of(what, line, t >= 0 && atomic_load(&taken) > again, t);
  of(what, "it goes on where it was, frames", went <= most, (double)went);
}
static void try(void) {
  counts();
  vsnd_mixer *m = vsnd_mixer_new(4), *second = vsnd_mixer_new(4);
  vsnd_start_output(m, VSND_SILENT, 0);
  double t = until(m, 1);
  step("the device takes the sound after s", t >= 0 && atomic_load(&taken) > 0, t);
  // (A second output ends while the rate is measured: the session stays the first one's.)
  vsnd_start_output(second, VSND_SILENT, 0);
  step("a second output has a device too", until(second, 1) >= 0, 0);
  vsnd_stop_output(second);
  const int64_t frames = vsnd_time(m), from = vsnd_now();
  usleep(3000000);
  const double rate = (double)(vsnd_time(m) - frames) / ((double)(vsnd_now() - from) / 1e9);
  step("frames a second, of 48000", rate > 47000 && rate < 49000, rate);
  step("the second output is gone, and the session is still the first one's", !vsnd_heard(second) && atomic_load(&given) == 0, atomic_load(&given));
  step("heard so many s later", vsnd_latency(m) > 0 && vsnd_latency(m) < 0.5, vsnd_latency(m));
  step("the session's rate", AVAudioSession.sharedInstance.sampleRate > 0, AVAudioSession.sharedInstance.sampleRate);

  NSDictionary *began = @{AVAudioSessionInterruptionTypeKey : @(AVAudioSessionInterruptionTypeBegan)};
  NSDictionary *ended = @{AVAudioSessionInterruptionTypeKey : @(AVAudioSessionInterruptionTypeEnded)};
  NSDictionary *pulled = @{AVAudioSessionRouteChangeReasonKey : @(AVAudioSessionRouteChangeReasonOldDeviceUnavailable)};
  NSDictionary *plugged = @{AVAudioSessionRouteChangeReasonKey : @(AVAudioSessionRouteChangeReasonNewDeviceAvailable)};
  rests(m, "a call", AVAudioSessionInterruptionNotification, began, AVAudioSessionInterruptionNotification, ended);
  rests(m, "a call whose end is never told", AVAudioSessionInterruptionNotification, began, UIApplicationDidBecomeActiveNotification, nil);
  rests(m, "behind another app", UIApplicationDidEnterBackgroundNotification, nil, UIApplicationWillEnterForegroundNotification, nil);
  rests(m, "headphones pulled out", AVAudioSessionRouteChangeNotification, pulled, @"velvet.person.back", nil);
  rests(m, "headphones pulled out, the app left", AVAudioSessionRouteChangeNotification, pulled, UIApplicationDidBecomeActiveNotification, nil);
  const int64_t on = vsnd_time(m);
  told(AVAudioSessionRouteChangeNotification, plugged);
  const int64_t wait = vsnd_now();
  while (vsnd_now() - wait < 10000000000 && vsnd_time(m) - on < 24000) usleep(500);
  step("headphones put in: it plays on", vsnd_heard(m) && vsnd_time(m) - on >= 24000, (double)(vsnd_time(m) - on));

  told(AVAudioSessionMediaServicesWereResetNotification, nil);
  step("the system's sound service ends: the device goes", until(m, 0) >= 0, 0);
  t = until(m, 1);
  step("  and a new one takes the sound", t >= 0, t);

  const int before = atomic_load(&given);
  vsnd_stop_output(m);
  step("nothing takes it after the end", !vsnd_heard(m), 0);
  step("  and the session is given back", counted(&given, before), atomic_load(&given));
  vsnd_mixer_free(m);
  vsnd_mixer_free(second);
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
