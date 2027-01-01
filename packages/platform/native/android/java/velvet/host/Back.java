// velvet/platform (internal), Android: "back" from Android 13 on. The system must know before the gesture whether the app wants it, so a callback
// is registered only while it does; without one the system shows where "back" leads and goes there.
package velvet.host;

import android.app.Activity;
import android.os.Build;
import android.window.BackEvent;
import android.window.OnBackAnimationCallback;
import android.window.OnBackInvokedCallback;
import android.window.OnBackInvokedDispatcher;

class Back {
  static Back of(Activity a) {
    return Build.VERSION.SDK_INT >= 34 ? new Shown(a) : Build.VERSION.SDK_INT >= 33 ? new Plain(a) : new Back();
  }

  // Android 10 to 12: VelvetActivity.onBackPressed.
  void wanted(boolean on) {}

  // Android 13: only that it happened.
  private static class Plain extends Back {
    private final Activity activity;
    private final OnBackInvokedCallback callback;
    private boolean registered;

    Plain(Activity a) {
      activity = a;
      callback = callback();
    }

    OnBackInvokedCallback callback() {
      return () -> Host.next(Native.back(0, Native.END, 1, 0));
    }

    @Override
    void wanted(boolean on) {
      if (on == registered) return;
      registered = on;
      OnBackInvokedDispatcher d = activity.getOnBackInvokedDispatcher();
      if (on) d.registerOnBackInvokedCallback(OnBackInvokedDispatcher.PRIORITY_DEFAULT, callback);
      else d.unregisterOnBackInvokedCallback(callback);
    }
  }

  // Android 14 and later: how far the finger is, too.
  private static final class Shown extends Plain {
    Shown(Activity a) {
      super(a);
    }

    @Override
    OnBackInvokedCallback callback() {
      return new OnBackAnimationCallback() {
        private int edge;

        // (A button has no edge. Android 14 and 15 say "left" for it all the same.)
        private void tell(int what, BackEvent e) {
          edge = e.getSwipeEdge() == BackEvent.EDGE_LEFT ? 1 : e.getSwipeEdge() == BackEvent.EDGE_RIGHT ? 2 : 0;
          Host.next(Native.back(0, what, e.getProgress(), edge));
        }

        @Override
        public void onBackStarted(BackEvent e) {
          tell(Native.BEGIN, e);
        }

        @Override
        public void onBackProgressed(BackEvent e) {
          tell(Native.MOVE, e);
        }

        @Override
        public void onBackInvoked() {
          int from = edge;
          edge = 0;
          Host.next(Native.back(0, Native.END, 1, from));
        }

        @Override
        public void onBackCancelled() {
          int from = edge;
          edge = 0;
          Host.next(Native.back(0, Native.CANCEL, 0, from));
        }
      };
    }
  }
}
