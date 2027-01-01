// velvet/platform (internal), Android: the running app, which outlives its activities: begun once in a process, and the one activity that
// stands for its window now. What the app wants next is done here: another turn, a picture, the keyboard, "back".
package velvet.host;

import android.os.Handler;
import android.os.Looper;
import android.view.Choreographer;

final class Host {
  private Host() {}

  private static final Handler hand = new Handler(Looper.getMainLooper());
  private static final Runnable turn = () -> next(Native.turn());
  private static final Choreographer.FrameCallback frame = Host::frame;
  private static boolean begun, frameAsked;
  private static int wants;
  private static VelvetActivity activity;

  // The newest activity has the window; what an older one still has to say counts no longer.
  static void enter(VelvetActivity a, String library) {
    if (activity != null) activity.view.letGo(); // (its own word that the surface is gone would come too late)
    activity = a;
    if (begun) return;
    System.loadLibrary(library);
    begun = true;
    next(Native.begin());
  }

  static void leave(VelvetActivity a) {
    if (activity != a) return;
    activity = null;
    stopFrames();
  }

  static boolean has(VelvetActivity a) {
    return activity == a;
  }

  static boolean wants(int bit) {
    return (wants & bit) != 0;
  }

  static void next(long next) {
    wants = (int) next;
    int due = (int) (next >> 32);
    hand.removeCallbacks(turn);
    if (due >= 0) hand.postDelayed(turn, due);
    if (activity == null) return;
    if (wants(Native.WANTS_PICTURE) && !frameAsked && activity.view.hasSurface()) {
      frameAsked = true;
      Choreographer.getInstance().postFrameCallback(frame);
    }
    activity.view.keyboard(wants(Native.WANTS_KEYBOARD), wants(Native.WANTS_TEXT));
    activity.back.wanted(wants(Native.WANTS_BACK));
  }

  static void stopFrames() {
    frameAsked = false;
    Choreographer.getInstance().removeFrameCallback(frame);
  }

  private static void frame(long nanos) {
    frameAsked = false;
    if (activity != null) activity.view.picture(nanos);
  }
}
