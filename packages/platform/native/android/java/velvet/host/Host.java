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
  private static boolean begun, over, seen, frameAsked;
  private static int wants, due = -1;
  private static VelvetActivity activity;

  // The newest activity has the window; what an older one still has to say counts no longer.
  static void enter(VelvetActivity a, String library, String variant, String allows) {
    if (activity != null) activity.view.letGo(); // (its own word that the surface is gone would come too late)
    activity = a;
    if (begun) return;
    Asks.app = a.getApplicationContext();
    System.loadLibrary(library);
    begun = true;
    if (variant != null) Native.variant(variant);
    if (allows != null) Native.allows(allows);
    Native.packed(a.getPackageCodePath());
    next(Native.begin());
    Sound.look();
  }

  static void leave(VelvetActivity a) {
    if (activity != a) return;
    if (over) System.exit(0);
    activity = null;
    stopFrames();
  }

  static boolean has(VelvetActivity a) {
    return activity == a && !over;
  }

  static boolean wants(int bit) {
    return (wants & bit) != 0;
  }

  static void next(long next) {
    wants = (int) next;
    due = (int) (next >> 32);
    hand.removeCallbacks(turn);
    if (wants(Native.WANTS_END)) end();
    if (activity == null || over) return;
    if (due >= 0 && seen) hand.postDelayed(turn, due);
    if (wants(Native.WANTS_PICTURE) && !frameAsked && activity.view.hasSurface()) {
      frameAsked = true;
      Choreographer.getInstance().postFrameCallback(frame);
    }
    activity.view.keyboard(wants(Native.WANTS_KEYBOARD), wants(Native.WANTS_KEYBOARD_ANEW), wants(Native.WANTS_TEXT));
    if (wants(Native.WANTS_HEARD)) activity.view.heard.changed();
    activity.back.wanted(wants(Native.WANTS_BACK));
  }

  // Behind another app only `wake` makes a turn. Seen again, the first is one for what was due meanwhile.
  static void front(int how) {
    boolean before = seen;
    seen = how != Native.FRONT_BEHIND;
    Sound.front(how);
    if (!seen) stopFrames();
    next(Native.front(0, how));
    if (seen && !before && !over) next(Native.turn());
  }

  // The app is over by its own doing: the activity goes, and the process with it, so that the next start is a fresh one.
  private static void end() {
    over = true;
    stopFrames();
    if (activity != null) activity.finishAndRemoveTask();
    else System.exit(0);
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
