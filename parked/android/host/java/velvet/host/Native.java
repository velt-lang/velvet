// velvet/platform (internal), Android: what Java calls of our C (host.c), the list of host.h. Each call is on the first thread, runs the app's
// turn and comes back with what the app wants next, as Host.next takes it.
package velvet.host;

import android.view.Surface;

final class Native {
  private Native() {}

  // vui_next in one number: the upper half the milliseconds to the next turn (-1: none), the lower half the bits WANTS_...
  static final int WANTS_PICTURE = 1, WANTS_KEYBOARD = 2, WANTS_BACK = 4, WANTS_TEXT = 8, WANTS_END = 16;
  static final int FRONT_BEHIND = 0, FRONT_SEEN = 1, FRONT_INPUT = 2;
  static final int BEGIN = 1, MOVE = 2, END = 3, CANCEL = 4; // of a finger, and of "back"
  static final int TEXT_MARK = 0, TEXT_INSERT = 1, TEXT_UNMARK = 2, TEXT_SELECT = 3;
  static final int EDIT_DELETE_BACK = 64, EDIT_DELETE_FORWARD = 65, EDIT_NEWLINE = 80;
  static final int FINGER_NUMBERS = 6; // id, what, x, y, width, time

  static native long begin();
  static native long turn();
  // `surface` null: it is gone, and nothing uses it once this returns. Size and edges in points.
  static native long surface(int window, Surface surface, double w, double h, double scale, double top, double right,
                             double bottom, double left);
  static native long picture(int window, double time, double interval);
  static native long fingers(int window, double[] all, int count, int mods);
  static native long key(int window, int key, int action, int mods, int code, String text);
  // selected, clause, replace: from and to in UTF-16 units, -1: none.
  static native long text(int window, int what, String text, int selectedFrom, int selectedTo, int clauseFrom, int clauseTo,
                          int replaceFrom, int replaceTo);
  static native long edit(int window, int edit);
  static native long keyboard(int window, double height, double seconds);
  static native long front(int window, int how);
  static native long back(int window, int what, double howFar, int edge);
  static native long link(int window, String url);
  static native long memory();
  static native long wishes();

  // host.c, on the first thread: a turn that `wake` asked for has run.
  @SuppressWarnings("unused")
  private static void woken(long next) {
    Host.next(next);
  }
}
