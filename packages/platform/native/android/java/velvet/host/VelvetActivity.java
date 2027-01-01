// velvet/platform (internal), Android: the one activity of an app. It draws nothing and decides nothing: it says to our C what the system
// says to it. Turning, another size, language or colours don't make it anew (the manifest's configChanges).
package velvet.host;

import android.app.Activity;
import android.content.Intent;
import android.content.pm.ActivityInfo;
import android.content.pm.PackageManager;
import android.content.res.Configuration;
import android.os.Build;
import android.os.Bundle;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;

public class VelvetActivity extends Activity {
  HostView view;
  Back back;
  private boolean started, resumed;
  private int front = -1;

  @Override
  protected void onCreate(Bundle saved) {
    super.onCreate(saved);
    view = new HostView(this);
    back = Back.of(this);
    wholeScreen();
    setContentView(view);
    view.requestFocus();
    Host.enter(this, named("velvet.library", "app"), packed("velvet.variant"), packed("velvet.allows"));
    // (Made anew from what was saved, or opened from the list of recent apps, it has the address of then once more.)
    if (saved == null) link(getIntent());
  }

  // What the manifest says by that name, as the app's library.
  private String named(String what, String without) {
    try {
      ActivityInfo info = getPackageManager().getActivityInfo(getComponentName(), PackageManager.GET_META_DATA);
      String name = info.metaData == null ? null : info.metaData.getString(what);
      return name == null ? without : name;
    } catch (PackageManager.NameNotFoundException e) {
      throw new IllegalStateException(e);
    }
  }

  // What the packer wrote by that name: which copy this is, or what the app said yes to. It is "=" and the text. (Without the "=" the
  // tools that pack would read a name of digits as a number, and 007 would be 7.) Null: none is there. What is there and isn't so is told
  // as nothing: no name, and no yes.
  private String packed(String what) {
    try {
      ActivityInfo info = getPackageManager().getActivityInfo(getComponentName(), PackageManager.GET_META_DATA);
      Object value = info.metaData == null ? null : info.metaData.get(what);
      if (value == null) return null;
      return value instanceof String && ((String) value).startsWith("=") ? ((String) value).substring(1) : "";
    } catch (PackageManager.NameNotFoundException e) {
      throw new IllegalStateException(e);
    }
  }

  // Under the bars and beside the camera too: what is covered is the app's to know, by the surface's edges.
  @SuppressWarnings("deprecation")
  private void wholeScreen() {
    Window w = getWindow();
    WindowManager.LayoutParams p = w.getAttributes();
    if (Build.VERSION.SDK_INT >= 30) {
      w.setDecorFitsSystemWindows(false);
      p.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS;
    } else {
      w.getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_LAYOUT_STABLE | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
          | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
      p.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
    }
    w.setAttributes(p);
  }

  private void link(Intent i) {
    if (i == null || i.getData() == null || !Intent.ACTION_VIEW.equals(i.getAction())) return;
    if ((i.getFlags() & Intent.FLAG_ACTIVITY_LAUNCHED_FROM_HISTORY) != 0) return;
    Host.next(Native.link(0, i.getDataString()));
  }

  @Override
  protected void onNewIntent(Intent i) {
    super.onNewIntent(i);
    setIntent(i);
    link(i);
  }

  // Seen without input is between: a dialog of the system over it, or the other half of a split screen.
  private void front() {
    int now = !started ? Native.FRONT_BEHIND : resumed && hasWindowFocus() ? Native.FRONT_INPUT : Native.FRONT_SEEN;
    if (now == front || !Host.has(this)) return;
    front = now;
    Host.front(now);
  }

  @Override
  protected void onStart() {
    super.onStart();
    started = true;
    front();
  }

  @Override
  protected void onResume() {
    super.onResume();
    resumed = true;
    front();
  }

  @Override
  public void onWindowFocusChanged(boolean has) {
    super.onWindowFocusChanged(has);
    front();
    if (has) view.focused();
  }

  @Override
  protected void onPause() {
    resumed = false;
    front();
    super.onPause();
  }

  @Override
  protected void onStop() {
    started = false;
    front();
    super.onStop();
  }

  @Override
  protected void onDestroy() {
    back.wanted(false);
    Host.leave(this);
    super.onDestroy();
  }

  @Override
  public void onConfigurationChanged(Configuration c) {
    super.onConfigurationChanged(c);
    if (!Host.has(this)) return;
    view.again(); // the scale can be another one, with the same number of pixels
    Host.next(Native.wishes());
  }

  @Override
  @SuppressWarnings("deprecation")
  public void onTrimMemory(int level) {
    super.onTrimMemory(level);
    // (UI_HIDDEN says only that nobody sees the app, which `front` has said.)
    boolean running = level == TRIM_MEMORY_RUNNING_LOW || level == TRIM_MEMORY_RUNNING_CRITICAL;
    if ((running || level >= TRIM_MEMORY_BACKGROUND) && Host.has(this)) Host.next(Native.memory());
  }

  // Android 10 to 12. Later ones ask the callback that Back has registered.
  @Override
  @SuppressWarnings("deprecation")
  public void onBackPressed() {
    if (Host.has(this) && Host.wants(Native.WANTS_BACK)) Host.next(Native.back(0, Native.END, 1, 0));
    else super.onBackPressed();
  }
}
