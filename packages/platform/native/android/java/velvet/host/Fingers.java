// velvet/platform (internal), Android: a MotionEvent as the numbers host.h wants: every finger of it, with the places between two pictures, oldest
// first. Android's number of a finger is the lowest that is free, as ours.
package velvet.host;

import android.os.Build;
import android.view.MotionEvent;

final class Fingers {
  double[] all = new double[16 * Native.FINGER_NUMBERS]; // grows, and is used again each time
  private int count;

  int read(MotionEvent e, double scale) {
    count = 0;
    int of = e.getActionIndex();
    switch (e.getActionMasked()) {
      case MotionEvent.ACTION_DOWN:
      case MotionEvent.ACTION_POINTER_DOWN:
        now(e, of, Native.BEGIN, scale);
        break;
      case MotionEvent.ACTION_MOVE:
        moved(e, scale);
        break;
      case MotionEvent.ACTION_UP:
      case MotionEvent.ACTION_POINTER_UP:
        // (Since Android 13 a palm is taken back by itself, while the others go on.)
        boolean back = Build.VERSION.SDK_INT >= 33 && (e.getFlags() & MotionEvent.FLAG_CANCELED) != 0;
        now(e, of, back ? Native.CANCEL : Native.END, scale);
        break;
      case MotionEvent.ACTION_CANCEL:
        for (int i = 0; i < e.getPointerCount(); i++) now(e, i, Native.CANCEL, scale);
        break;
      default:
        break;
    }
    return count;
  }

  private void moved(MotionEvent e, double scale) {
    for (int past = 0; past < e.getHistorySize(); past++)
      for (int i = 0; i < e.getPointerCount(); i++)
        add(e.getPointerId(i), Native.MOVE, e.getHistoricalX(i, past), e.getHistoricalY(i, past),
            e.getHistoricalTouchMajor(i, past), e.getHistoricalEventTime(past), scale);
    for (int i = 0; i < e.getPointerCount(); i++) now(e, i, Native.MOVE, scale);
  }

  private void now(MotionEvent e, int i, int what, double scale) {
    add(e.getPointerId(i), what, e.getX(i), e.getY(i), e.getTouchMajor(i), e.getEventTime(), scale);
  }

  // `at`: milliseconds of the same clock as System.nanoTime.
  private void add(int id, int what, double x, double y, double wide, long at, double scale) {
    int i = count++ * Native.FINGER_NUMBERS;
    if (i == all.length) all = java.util.Arrays.copyOf(all, 2 * i);
    all[i] = id;
    all[i + 1] = what;
    all[i + 2] = x / scale;
    all[i + 3] = y / scale;
    all[i + 4] = wide / scale;
    all[i + 5] = at / 1000.0;
  }
}
