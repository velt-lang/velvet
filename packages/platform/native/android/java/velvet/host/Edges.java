// velvet/platform (internal), Android: what covers the window: the bars and the camera (edges), and the keyboard's height, which comes by itself.
package velvet.host;

import android.graphics.Insets;
import android.os.Build;
import android.view.DisplayCutout;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowInsetsAnimation;
import java.util.List;

final class Edges {
  double top, right, bottom, left; // in pixels
  private double keyboard, told; // from the window's bottom, in pixels
  private boolean moving;
  private final HostView view;

  Edges(HostView v) {
    view = v;
    if (Build.VERSION.SDK_INT >= 30) Moves.listen(this, v);
  }

  // Gives whether the edges are others than before. The keyboard is told from here, unless it has begun to move: then at
  // `started`, which knows for how long.
  boolean read(WindowInsets all) {
    double t = top, r = right, b = bottom, l = left;
    if (all == null) return false;
    if (Build.VERSION.SDK_INT >= 30) {
      Insets e = all.getInsets(WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout());
      set(e.top, e.right, e.bottom, e.left);
      keyboard = all.getInsets(WindowInsets.Type.ime()).bottom;
    } else {
      old(all);
    }
    if (!moving) tell(0);
    return t != top || r != right || b != bottom || l != left;
  }

  // Android 10 has one number for the bar at the bottom and the keyboard over it, and one without the keyboard.
  @SuppressWarnings("deprecation")
  private void old(WindowInsets all) {
    DisplayCutout c = all.getDisplayCutout();
    int ct = c == null ? 0 : c.getSafeInsetTop(), cr = c == null ? 0 : c.getSafeInsetRight();
    int cb = c == null ? 0 : c.getSafeInsetBottom(), cl = c == null ? 0 : c.getSafeInsetLeft();
    set(Math.max(all.getStableInsetTop(), ct), Math.max(all.getStableInsetRight(), cr),
        Math.max(all.getStableInsetBottom(), cb), Math.max(all.getStableInsetLeft(), cl));
    int now = all.getSystemWindowInsetBottom();
    keyboard = now > all.getStableInsetBottom() ? now : 0;
  }

  private void set(double t, double r, double b, double l) {
    top = t;
    right = r;
    bottom = b;
    left = l;
  }

  private void tell(double seconds) {
    if (keyboard == told || !view.current()) return;
    told = keyboard;
    Host.next(Native.keyboard(0, keyboard / view.scale(), seconds));
  }

  // The system gives the insets of the movement's end between `onPrepare` and `onStart`.
  private static final class Moves extends WindowInsetsAnimation.Callback {
    private final Edges edges;

    private Moves(Edges e) {
      super(DISPATCH_MODE_STOP);
      edges = e;
    }

    static void listen(Edges e, View v) {
      v.setWindowInsetsAnimationCallback(new Moves(e));
    }

    private static boolean keyboards(WindowInsetsAnimation a) {
      return (a.getTypeMask() & WindowInsets.Type.ime()) != 0;
    }

    @Override
    public void onPrepare(WindowInsetsAnimation a) {
      if (keyboards(a)) edges.moving = true;
    }

    @Override
    public WindowInsetsAnimation.Bounds onStart(WindowInsetsAnimation a, WindowInsetsAnimation.Bounds b) {
      // (A negative length: the user's finger moves it.)
      if (keyboards(a)) edges.tell(Math.max(a.getDurationMillis(), 0) / 1000.0);
      return b;
    }

    @Override
    public WindowInsets onProgress(WindowInsets all, List<WindowInsetsAnimation> running) {
      return all;
    }

    @Override
    public void onEnd(WindowInsetsAnimation a) {
      if (!keyboards(a)) return;
      edges.moving = false;
      edges.read(edges.view.getRootWindowInsets());
    }
  }
}
