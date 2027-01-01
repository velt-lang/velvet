// platform (internal): a screen reader for tries, for an emulator: it does to one node what TalkBack does when its user acts, the action on
// the node itself, with no finger. So a press here came through Heard.java and not through the view's touches. reader.sh builds and runs it.
//   -e act click|focus -e name <what the node says, _ for a space>
// It runs in the system's old `uiautomator runtest`, which is in every image and needs no app of ours installed.
package velvet.reader;

import android.app.UiAutomation;
import android.view.accessibility.AccessibilityNodeInfo;
import com.android.uiautomator.core.UiDevice;
import com.android.uiautomator.testrunner.UiAutomatorTestCase;
import java.lang.reflect.Field;

public class Reader extends UiAutomatorTestCase {
  private static final long DEADLINE = 5000; // ms, for the tree to be there and for an action to show

  // The runner keeps its connection to the system to itself: it is the only one a program without an app can have.
  private static Object kept(Object by, String name) throws Exception {
    for (Class<?> c = by.getClass(); c != null; c = c.getSuperclass()) {
      try {
        Field f = c.getDeclaredField(name);
        f.setAccessible(true);
        return f.get(by);
      } catch (NoSuchFieldException e) {
        // the class above may have it
      }
    }
    throw new NoSuchFieldException(name);
  }

  private static CharSequence says(AccessibilityNodeInfo n) {
    return n.getContentDescription() != null ? n.getContentDescription() : n.getText();
  }

  private static AccessibilityNodeInfo find(AccessibilityNodeInfo in, String name) {
    if (in == null) return null;
    CharSequence said = says(in);
    if (said != null && name.contentEquals(said)) return in;
    for (int i = 0; i < in.getChildCount(); i++) {
      AccessibilityNodeInfo found = find(in.getChild(i), name);
      if (found != null) return found;
    }
    return null;
  }

  // Every node's words in the tree's order, with | between: what the screen says.
  private static void all(AccessibilityNodeInfo in, StringBuilder to) {
    if (in == null) return;
    CharSequence said = says(in);
    if (said != null) to.append(said).append('|');
    for (int i = 0; i < in.getChildCount(); i++) all(in.getChild(i), to);
  }

  private static String screen(UiAutomation reader) {
    StringBuilder to = new StringBuilder();
    all(reader.getRootInActiveWindow(), to);
    return to.toString();
  }

  public void testAct() throws Exception {
    String name = getParams().getString("name").replace('_', ' '), act = getParams().getString("act", "click");
    UiAutomation reader = (UiAutomation) kept(kept(UiDevice.getInstance(), "mUiAutomationBridge"), "mUiAutomation");
    long until = System.currentTimeMillis() + DEADLINE, waited = System.currentTimeMillis();
    AccessibilityNodeInfo node = null;
    while ((node = find(reader.getRootInActiveWindow(), name)) == null && System.currentTimeMillis() < until) Thread.sleep(50);
    assertNotNull("no node says '" + name + "'; the screen: " + screen(reader), node);
    System.out.println("READER found '" + name + "' (" + node.getClassName() + ") after " + (System.currentTimeMillis() - waited) + " ms");
    String before = screen(reader);
    boolean focus = act.equals("focus");
    boolean done = node.performAction(focus ? AccessibilityNodeInfo.ACTION_ACCESSIBILITY_FOCUS : AccessibilityNodeInfo.ACTION_CLICK);
    System.out.println("READER " + act + ": " + done);
    until = System.currentTimeMillis() + DEADLINE;
    if (focus) {
      AccessibilityNodeInfo has = null;
      while (System.currentTimeMillis() < until) {
        has = reader.getRootInActiveWindow() == null ? null : reader.getRootInActiveWindow().findFocus(AccessibilityNodeInfo.FOCUS_ACCESSIBILITY);
        if (has != null) break;
        Thread.sleep(50);
      }
      System.out.println("READER focus is on: " + (has == null ? "" : says(has)));
    } else {
      // A press shows as other words on the screen; none within the deadline is an answer too.
      while (screen(reader).equals(before) && System.currentTimeMillis() < until) Thread.sleep(50);
    }
    if (android.os.Build.VERSION.SDK_INT >= 30) System.out.println("READER state: " + node.getStateDescription());
    System.out.println("READER before: " + before);
    System.out.println("READER after: " + screen(reader));
  }
}
