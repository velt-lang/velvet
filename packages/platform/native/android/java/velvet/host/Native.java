// velvet/platform (internal), Android: what Java calls of our C (host.c), the list of host.h. Each call is on the first thread, runs the app's
// turn and comes back with what the app wants next, as Host.next takes it.
package velvet.host;

import android.view.Surface;

final class Native {
  private Native() {}

  // vui_next in one number: the upper half the milliseconds to the next turn (-1: none), the lower half the bits WANTS_...
  static final int WANTS_PICTURE = 1, WANTS_KEYBOARD = 2, WANTS_BACK = 4, WANTS_TEXT = 8, WANTS_END = 16, WANTS_HEARD = 32,
                   WANTS_KEYBOARD_ANEW = 64;
  static final int FRONT_BEHIND = 0, FRONT_SEEN = 1, FRONT_INPUT = 2;
  static final int BEGIN = 1, MOVE = 2, END = 3, CANCEL = 4; // of a finger, and of "back"
  static final int TEXT_MARK = 0, TEXT_INSERT = 1, TEXT_UNMARK = 2, TEXT_SELECT = 3;
  static final int EDIT_DELETE_BACK = 64, EDIT_DELETE_FORWARD = 65, EDIT_NEWLINE = 80;
  static final int FINGER_NUMBERS = 6; // id, what, x, y, width, time
  // A field's VUI_KIND_… and VUI_FIELD_… (vui.h).
  static final int KIND_TEXT = 0, KIND_MAIL = 1, KIND_ADDRESS = 2, KIND_NUMBER = 3, KIND_PHONE = 4, KIND_SEARCH = 5, KIND_DECIMAL = 6,
                   KIND_CODE = 7;
  static final int FIELD_SECRET = 1, FIELD_LINES = 2, FIELD_GO = 4, FIELD_FIND = 8, FIELD_SEND = 16, FIELD_NEXT = 32, FIELD_DONE = 64, FIELD_BARE = 256;
  static final int FIELD_NUMBERS = 5; // where its text begins, selected from and to, kind, flags

  // Which copy of the app was packed; before `begin`, or not at all.
  static native void variant(String name);
  // What the app said yes to, names with a blank between them; the same.
  static native void allows(String names);
  // The app's package, a file: its own files lie in it (packages/files). Before `begin`.
  static native void packed(String path);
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
  // So many units, or with `points` 1 code points, go before and after the caret: where the view has no text to count in.
  static native long delete(int window, int before, int after, int points);
  // The field that is typed into, as the last call left it (vui_host_field_now): its text, "" of a secret one; null: none is.
  static native String field(int window, int[] numbers);
  // A screen reader (host.h). Somebody listens, or nobody; and what a listener asks of a node, a VUI_ASK_….
  static native long heard(int window, boolean on);
  static native long ask(int window, long id, int ask, int which, double x, double y, String text);
  // heard.c: one node, null: there is none. Its texts come back, its numbers are put into the two arrays (Heard.java names them).
  static native String[] heardNode(int window, long id, long[] numbers, double[] places);
  static native long heardChild(int window, long id, int which);
  static native String heardAction(int window, long id, int which);
  static native long heardAt(int window, double x, double y);
  static native long heardFocus(int window);
  // The kinds of what changed; `many[0]`: how many nodes, their ids in `ids`, -1: read all anew.
  static native int heardChanged(int window, long[] ids, int[] many);
  static native String heardSaid(int window, int[] urgent);
  // sound.c: the system wants silence for a reason (Sound.java names them), or no more; and whether the app has an output at all.
  static native void soundRest(int why, boolean on);
  static native boolean soundWanted();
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
    Sound.look();
  }
}
