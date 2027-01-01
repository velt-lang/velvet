// velvet/sound (internal), iOS: when the app's sound rests (sound.h, "for the system's side of an app"). On iOS that side is here
// and not in the view, as everything the system says of the sound comes as a notification that any part of the app can hear. Only
// a finger on the app is the view's to tell, which it does by a notification of its own, PERSON_BACK: the two packages know nothing
// else of each other, and an app without sound links and runs.
#import <AVFAudio/AVFAudio.h>
#import <UIKit/UIKit.h>
#include <stdatomic.h>

#include "ios.h"

static NSString *const PERSON_BACK = @"velvet.person.back";

static atomic_int ended;
int32_t vsnd_session_age(void) { return atomic_load(&ended); }

// (Whoever hears stays for the life of the process, as the session does.)
static void hear(NSNotificationName what, void (^then)(NSNotification *)) {
  [NSNotificationCenter.defaultCenter addObserverForName:what object:nil queue:nil usingBlock:then];
}

void vsnd_session_listen(void) {
  static dispatch_once_t once;
  dispatch_once(&once, ^{
    // A call, an alarm, or another app that the system gave the sound to.
    hear(AVAudioSessionInterruptionNotification, ^(NSNotification *n) {
      NSNumber *type = n.userInfo[AVAudioSessionInterruptionTypeKey];
      vsnd_rest(VSND_REST_OTHER, type.unsignedIntegerValue == AVAudioSessionInterruptionTypeBegan);
    });
    // Headphones were pulled out, and the loudspeaker would be next.
    hear(AVAudioSessionRouteChangeNotification, ^(NSNotification *n) {
      NSNumber *why = n.userInfo[AVAudioSessionRouteChangeReasonKey];
      if (why.unsignedIntegerValue == AVAudioSessionRouteChangeReasonOldDeviceUnavailable) vsnd_rest(VSND_REST_LOUD, 1);
    });
    hear(AVAudioSessionMediaServicesWereResetNotification, ^(NSNotification *n) {
      atomic_fetch_add(&ended, 1);
    });
    hear(UIApplicationDidEnterBackgroundNotification, ^(NSNotification *n) {
      vsnd_rest(VSND_REST_BEHIND, 1);
    });
    hear(UIApplicationWillEnterForegroundNotification, ^(NSNotification *n) {
      vsnd_rest(VSND_REST_BEHIND, 0);
    });
    // The person is at the app again. The end of an interruption is not always told (Apple's "Handling audio interruptions":
    // that signal may never arrive): the sound is asked for anew here, and while the system refuses it no device opens, which
    // the output tries again by itself.
    hear(UIApplicationDidBecomeActiveNotification, ^(NSNotification *n) {
      vsnd_rest(VSND_REST_OTHER | VSND_REST_LOUD, 0);
    });
    hear(PERSON_BACK, ^(NSNotification *n) {
      vsnd_rest(VSND_REST_LOUD, 0);
    });
  });
}
