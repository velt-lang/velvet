// velvet/platform (internal), Android: what TalkBack hears of the view. The app's tree is kept in C (host.h, "a screen reader"); this gives it
// to the system a node at a time, as virtual children of the one view, and carries back what a listener asks. It makes a node of what a
// reader stops at alone, all of them children of the view, in the tree's order: what only holds others is no stop on a phone.
package velvet.host;

import android.graphics.Rect;
import android.os.Build;
import android.os.Bundle;
import android.view.MotionEvent;
import android.view.View;
import android.view.accessibility.AccessibilityEvent;
import android.view.accessibility.AccessibilityManager;
import android.view.accessibility.AccessibilityNodeInfo;
import android.view.accessibility.AccessibilityNodeProvider;
import java.util.ArrayList;
import java.util.HashMap;

final class Heard extends AccessibilityNodeProvider implements AccessibilityManager.AccessibilityStateChangeListener {
  // heard.c's arrays.
  private static final int NUMBERS = 14, PLACES = 8;
  private static final int ID = 0, STATES = 3, CAN = 4, MORE = 5, CHILDREN = 6, ACTIONS = 7, FROM = 8, TO = 9, HEADING = 13;
  private static final int NAME = 0, DESCRIPTION = 1, VALUE = 2, PLACEHOLDER = 3, SAID = 4, STATES_SAID = 5, CLASS = 6;
  // native/common/heard.h and vui.h, as far as they are used here.
  private static final int CAN_PRESS = 1, CAN_FOCUS = 2, CAN_STEP = 4, CAN_SET_TEXT = 16, CAN_OPEN = 64, CAN_CLOSE = 128,
                           CAN_SHOW = 256, CAN_DISMISS = 512, CAN_SCROLL = 2048;
  private static final int ASK_NAMED = 4096;
  private static final int PAGE_UP = 11, PAGE_DOWN = 12;
  private static final int NODE_WHOLE = 1, NODE_STOP = 4;
  private static final int CHANGE_SCREEN = 1, CHANGE_NODES = 2, CHANGE_FOCUS = 4, CHANGE_SAID = 8;
  private static final int MOST_DEEP = 64;

  private final HostView view;
  private final AccessibilityManager all;
  private final long[] numbers = new long[NUMBERS];
  private final double[] places = new double[PLACES];
  // Android's ids are 32 bits and the tree's 64: one for each node that was ever given out, until nobody listens.
  private final HashMap<Long, Integer> mine = new HashMap<>();
  private final ArrayList<Long> theirs = new ArrayList<>();
  private boolean listening;
  private int looked = View.NO_ID, hovered = View.NO_ID; // which node TalkBack's own focus is on, and which a finger explores

  Heard(HostView v) {
    view = v;
    all = v.getContext().getSystemService(AccessibilityManager.class);
    all.addAccessibilityStateChangeListener(this);
  }

  // Somebody listens, or nobody any more: also asked when the view has its window again. "Nobody" is believed only after some
  // seconds: a reader that connects, or one that follows another, makes the system say "nobody" and "somebody" in a row, and a tree
  // that was let go meanwhile would be missing for the first thing it asks.
  void look() {
    boolean now = all.isEnabled();
    view.removeCallbacks(deaf);
    if (!now) {
      if (listening) view.postDelayed(deaf, QUIET_MS);
      return;
    }
    if (listening || !view.current()) return;
    listening = true;
    Host.next(Native.heard(0, true));
  }

  private static final int QUIET_MS = 5000;
  private final Runnable deaf = this::nobody;

  private void nobody() {
    if (!listening || all.isEnabled()) return;
    listening = false;
    mine.clear();
    theirs.clear();
    looked = hovered = View.NO_ID;
    if (view.current()) Host.next(Native.heard(0, false));
  }

  @Override
  public void onAccessibilityStateChanged(boolean enabled) {
    look();
  }

  private int idOf(long id) {
    Integer known = mine.get(id);
    if (known != null) return known;
    theirs.add(id);
    mine.put(id, theirs.size() - 1);
    return theirs.size() - 1;
  }

  private long nodeOf(int virtual) {
    return virtual >= 0 && virtual < theirs.size() ? theirs.get(virtual) : 0;
  }

  // Every stop under `id`, in the tree's order.
  private void stops(long id, int deep, ArrayList<Long> into) {
    if (deep > MOST_DEEP || Native.heardNode(0, id, numbers, places) == null) return;
    boolean stop = (numbers[MORE] & NODE_STOP) != 0;
    int children = (int) numbers[CHILDREN];
    long own = numbers[ID];
    if (stop) into.add(own);
    for (int i = 0; i < children; i++) stops(Native.heardChild(0, own, i), deep + 1, into);
  }

  @Override
  public AccessibilityNodeInfo createAccessibilityNodeInfo(int virtual) {
    if (!listening || !view.current()) return null;
    if (virtual == View.NO_ID) {
      AccessibilityNodeInfo host = AccessibilityNodeInfo.obtain(view);
      view.onInitializeAccessibilityNodeInfo(host);
      ArrayList<Long> under = new ArrayList<>();
      stops(0, 0, under);
      if (under.isEmpty()) {
        // The app was only just told that somebody listens, and its tree comes with its next turn: that turn is taken now, so
        // that the first question isn't answered with nothing. (If it needs a picture first, the change is told when it comes.)
        Host.next(Native.turn());
        stops(0, 0, under);
      }
      for (long id : under) host.addChild(view, idOf(id));
      return host;
    }
    String[] texts = Native.heardNode(0, nodeOf(virtual), numbers, places);
    if (texts == null) return null;
    AccessibilityNodeInfo n = AccessibilityNodeInfo.obtain(view, virtual);
    int states = (int) numbers[STATES], can = (int) numbers[CAN];
    int checked = states & 3, expanded = states >> 2 & 3, selected = states >> 4 & 3;
    boolean field = texts[CLASS].equals("android.widget.EditText");
    n.setPackageName(view.getContext().getPackageName());
    n.setClassName(texts[CLASS].isEmpty() ? "android.view.View" : texts[CLASS]);
    n.setParent(view);
    n.setVisibleToUser(true);
    n.setImportantForAccessibility(true);
    // A field's text is its value, and its name what it is called; anything else is called by its name, with what is said of it.
    String value = texts[SAID].isEmpty() ? texts[VALUE] : texts[SAID];
    // How it is now, in the app's own words: required, invalid, and a value beside a name.
    String state = texts[STATES_SAID];
    if (field) {
      n.setText(value);
      n.setHintText(texts[NAME].isEmpty() ? texts[PLACEHOLDER] : texts[NAME]);
      n.setEditable((can & CAN_SET_TEXT) != 0);
      n.setPassword((states >> 14 & 1) != 0);
      if (numbers[FROM] >= 0 && !n.isPassword()) n.setTextSelection((int) numbers[FROM], (int) numbers[TO]);
    } else if (texts[CLASS].equals("android.widget.TextView")) {
      // What is a text is one to the reader too: it reads it, and spells it when asked, which a description isn't for.
      n.setText(texts[NAME].isEmpty() ? value : texts[NAME]);
    } else {
      n.setContentDescription(texts[NAME].isEmpty() ? value : texts[NAME]);
      if (!texts[NAME].isEmpty()) state = joined(value, state);
    }
    if (!state.isEmpty()) {
      // (Android 10 has no place for it: there it is said after the name. So it is where the system says "checked" or "not checked" of its
      // own accord, which a state of ours would take the place of; "mixed" is none of the two, and takes it.)
      if (Build.VERSION.SDK_INT >= 30 && (checked == 0 || checked == 3)) n.setStateDescription(state);
      else if (field) n.setHintText(joined(text(n.getHintText()), state));
      else if (n.getText() != null) n.setText(joined(text(n.getText()), state));
      else n.setContentDescription(joined(text(n.getContentDescription()), state));
    }
    if (!texts[DESCRIPTION].isEmpty()) n.setTooltipText(texts[DESCRIPTION]);
    double s = view.scale();
    int[] at = new int[2];
    view.getLocationOnScreen(at);
    Rect box = new Rect((int) Math.floor(places[0] * s), (int) Math.floor(places[1] * s),
        (int) Math.ceil((places[0] + places[2]) * s), (int) Math.ceil((places[1] + places[3]) * s));
    box.offset(at[0], at[1]);
    n.setBoundsInScreen(box);
    n.setEnabled((states >> 7 & 1) == 0);
    n.setCheckable(checked != 0);
    n.setChecked(checked >= 2);
    n.setSelected(selected == 2);
    n.setHeading(numbers[HEADING] != 0);
    n.setFocusable((can & CAN_FOCUS) != 0);
    n.setFocused(Native.heardFocus(0) == numbers[ID]);
    n.setClickable((can & CAN_PRESS) != 0);
    n.setAccessibilityFocused(looked == virtual);
    n.addAction(looked == virtual ? AccessibilityNodeInfo.AccessibilityAction.ACTION_CLEAR_ACCESSIBILITY_FOCUS
        : AccessibilityNodeInfo.AccessibilityAction.ACTION_ACCESSIBILITY_FOCUS);
    if ((can & CAN_PRESS) != 0) n.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_CLICK);
    if ((can & CAN_FOCUS) != 0) n.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_FOCUS);
    if ((can & CAN_SET_TEXT) != 0 && !n.isPassword()) n.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_SET_TEXT);
    if ((can & (CAN_SCROLL | CAN_STEP)) != 0) {
      n.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_SCROLL_FORWARD);
      n.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_SCROLL_BACKWARD);
    }
    if ((can & CAN_OPEN) != 0 && expanded != 2) n.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_EXPAND);
    if ((can & CAN_CLOSE) != 0 && expanded == 2) n.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_COLLAPSE);
    if ((can & CAN_SHOW) != 0) n.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_SHOW_ON_SCREEN);
    if ((can & CAN_DISMISS) != 0) n.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_DISMISS);
    // Its other actions by their names, which are the app's own words: each has an id of its own above Android's.
    long id = numbers[ID];
    int named = (int) numbers[ACTIONS];
    for (int i = 0; i < named; i++) {
      String name = Native.heardAction(0, id, i);
      if (name != null) n.addAction(new AccessibilityNodeInfo.AccessibilityAction(FIRST_NAMED + i, name));
    }
    return n;
  }

  private static String text(CharSequence s) {
    return s == null ? "" : s.toString();
  }
  private static String joined(String a, String b) {
    return a.isEmpty() ? b : b.isEmpty() ? a : a + ", " + b;
  }

  private static final int FIRST_NAMED = 0x01000000;

  @Override
  public boolean performAction(int virtual, int action, Bundle with) {
    if (virtual == View.NO_ID) return view.performAccessibilityAction(action, with);
    long id = nodeOf(virtual);
    if (id == 0 || !view.current()) return false;
    if (action == AccessibilityNodeInfo.ACTION_ACCESSIBILITY_FOCUS || action == AccessibilityNodeInfo.ACTION_CLEAR_ACCESSIBILITY_FOCUS) {
      boolean on = action == AccessibilityNodeInfo.ACTION_ACCESSIBILITY_FOCUS;
      if (on == (looked == virtual)) return false;
      looked = on ? virtual : View.NO_ID;
      view.invalidate();
      tell(virtual, on ? AccessibilityEvent.TYPE_VIEW_ACCESSIBILITY_FOCUSED : AccessibilityEvent.TYPE_VIEW_ACCESSIBILITY_FOCUS_CLEARED);
      // What is scrolled out of sight has a node too. The reader goes on to it, and the app brings it into sight; of a list that makes its
      // rows as they are needed the next ones come with that, so that the reader doesn't end at the last one made.
      if (on) Host.next(Native.ask(0, id, CAN_SHOW, 0, 0, 0, null));
      return true;
    }
    int ask, which = 0;
    String text = null;
    if (action == AccessibilityNodeInfo.ACTION_CLICK) ask = CAN_PRESS;
    else if (action == AccessibilityNodeInfo.ACTION_FOCUS) ask = CAN_FOCUS;
    else if (action == AccessibilityNodeInfo.ACTION_EXPAND) ask = CAN_OPEN;
    else if (action == AccessibilityNodeInfo.ACTION_COLLAPSE) ask = CAN_CLOSE;
    else if (action == AccessibilityNodeInfo.ACTION_DISMISS) ask = CAN_DISMISS;
    else if (action == AccessibilityNodeInfo.AccessibilityAction.ACTION_SHOW_ON_SCREEN.getId()) ask = CAN_SHOW;
    else if (action == AccessibilityNodeInfo.ACTION_SET_TEXT) {
      CharSequence given = with == null ? null : with.getCharSequence(AccessibilityNodeInfo.ACTION_ARGUMENT_SET_TEXT_CHARSEQUENCE);
      ask = CAN_SET_TEXT;
      text = given == null ? "" : given.toString();
    } else if (action == AccessibilityNodeInfo.ACTION_SCROLL_FORWARD || action == AccessibilityNodeInfo.ACTION_SCROLL_BACKWARD) {
      // What has steps takes one; what scrolls, a page.
      boolean on = action == AccessibilityNodeInfo.ACTION_SCROLL_FORWARD;
      if (Native.heardNode(0, id, numbers, places) == null) return false;
      boolean steps = (numbers[CAN] & CAN_STEP) != 0;
      ask = steps ? CAN_STEP : CAN_SCROLL;
      which = steps ? (on ? 1 : -1) : on ? PAGE_DOWN : PAGE_UP;
    } else if (action >= FIRST_NAMED) {
      ask = ASK_NAMED;
      which = action - FIRST_NAMED;
    } else {
      return false;
    }
    Host.next(Native.ask(0, id, ask, which, 0, 0, text));
    return true;
  }

  @Override
  public AccessibilityNodeInfo findFocus(int which) {
    if (which == AccessibilityNodeInfo.FOCUS_ACCESSIBILITY) return looked == View.NO_ID ? null : createAccessibilityNodeInfo(looked);
    long id = listening ? Native.heardFocus(0) : 0;
    return id == 0 ? null : createAccessibilityNodeInfo(idOf(id));
  }

  private void tell(int virtual, int what) {
    if (!all.isEnabled() || view.getParent() == null) return;
    AccessibilityEvent e = AccessibilityEvent.obtain(what);
    e.setPackageName(view.getContext().getPackageName());
    e.setSource(view, virtual);
    view.getParent().requestSendAccessibilityEvent(view, e);
  }

  // The app's tree is another (Native.WANTS_HEARD): the system is told which part, and what is to be said.
  void changed() {
    if (!listening) return;
    long[] ids = new long[16];
    int[] many = new int[1], urgent = new int[1];
    int kinds = Native.heardChanged(0, ids, many);
    if ((kinds & CHANGE_SCREEN) != 0 || many[0] < 0) {
      // (Which nodes there are is another: the view's own node is read anew.)
      view.sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
    } else if ((kinds & CHANGE_NODES) != 0) {
      view.sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
      for (int i = 0; i < many[0]; i++) {
        Integer known = mine.get(ids[i]);
        if (known != null) tell(known, AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
      }
    }
    if ((kinds & CHANGE_FOCUS) != 0) {
      long id = Native.heardFocus(0);
      if (id != 0) tell(idOf(id), AccessibilityEvent.TYPE_VIEW_FOCUSED);
    }
    if ((kinds & CHANGE_SAID) != 0) {
      for (String text = Native.heardSaid(0, urgent); text != null; text = Native.heardSaid(0, urgent)) view.announceForAccessibility(text);
    }
  }

  // A finger that explores: the node under it is told as entered, and the one before as left. False: nobody explores.
  boolean hover(MotionEvent e) {
    if (!listening || !all.isTouchExplorationEnabled()) return false;
    double s = view.scale();
    long id = e.getActionMasked() == MotionEvent.ACTION_HOVER_EXIT ? 0 : Native.heardAt(0, e.getX() / s, e.getY() / s);
    int now = id == 0 ? View.NO_ID : idOf(id);
    if (now == hovered) return true;
    if (hovered != View.NO_ID) tell(hovered, AccessibilityEvent.TYPE_VIEW_HOVER_EXIT);
    if (now != View.NO_ID) tell(now, AccessibilityEvent.TYPE_VIEW_HOVER_ENTER);
    hovered = now;
    return true;
  }
}
