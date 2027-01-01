// velvet/platform (internal), Android: the view that our C draws into, and through which fingers, keys and text come.
package velvet.host;

import android.content.Context;
import android.graphics.PixelFormat;
import android.view.Display;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.Surface;
import android.view.SurfaceHolder;
import android.view.SurfaceView;
import android.view.WindowInsets;
import android.view.accessibility.AccessibilityNodeProvider;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputConnection;
import android.view.inputmethod.InputMethodManager;
import java.util.Arrays;

final class HostView extends SurfaceView implements SurfaceHolder.Callback2 {
  private final VelvetActivity activity;
  private final Edges edges;
  private final Fingers fingers = new Fingers();
  private final Typing typing = new Typing(this);
  final Heard heard;
  private Surface surface; // null: there is none
  private int width, height;
  private final double[] told = new double[7]; // the last numbers of `tell`; the first is 0 when a surface is new
  private final Runnable later = this::settled;
  private boolean keyboardUp;

  HostView(VelvetActivity a) {
    super(a);
    activity = a;
    edges = new Edges(this);
    setFocusable(true);
    setFocusableInTouchMode(true);
    setDefaultFocusHighlightEnabled(false);
    getHolder().setFormat(PixelFormat.RGBA_8888);
    getHolder().addCallback(this);
    heard = new Heard(this);
    setImportantForAccessibility(IMPORTANT_FOR_ACCESSIBILITY_YES);
  }

  // --- A screen reader: the app's nodes are this view's, though none of them is a view.

  @Override
  public AccessibilityNodeProvider getAccessibilityNodeProvider() {
    return heard;
  }

  @Override
  public boolean dispatchHoverEvent(MotionEvent e) {
    return heard.hover(e) || super.dispatchHoverEvent(e);
  }

  @Override
  protected void onAttachedToWindow() {
    super.onAttachedToWindow();
    heard.look();
  }

  boolean current() {
    return Host.has(activity);
  }

  boolean hasSurface() {
    return surface != null;
  }

  double scale() {
    return getResources().getDisplayMetrics().density;
  }

  // Edges or scale are others. When the phone turns they come before the size that they belong to, mostly within the same message of the
  // system's: so it is told after that one, and not at all if `surfaceChanged` came meanwhile and told it.
  void again() {
    removeCallbacks(later);
    post(later);
  }

  // (The view has its new size already, and the surface not: `surfaceChanged` comes.)
  private void settled() {
    if (width == getWidth() && height == getHeight()) tell();
  }

  // The surface as it is now: its size and what covers it in one call, so that turning is one layout.
  private void tell() {
    removeCallbacks(later);
    if (surface == null || !current()) return;
    double s = scale();
    double[] now = {width / s, height / s, s, edges.top / s, edges.right / s, edges.bottom / s, edges.left / s};
    if (Arrays.equals(now, told)) return;
    System.arraycopy(now, 0, told, 0, now.length);
    Host.next(Native.surface(0, surface, now[0], now[1], now[2], now[3], now[4], now[5], now[6]));
  }

  @Override
  public void surfaceCreated(SurfaceHolder holder) {} // `surfaceChanged` always follows, with the size

  @Override
  public void surfaceChanged(SurfaceHolder holder, int format, int w, int h) {
    surface = holder.getSurface();
    width = w;
    height = h;
    edges.read(getRootWindowInsets());
    tell();
  }

  @Override
  public void surfaceRedrawNeeded(SurfaceHolder holder) {
    picture(System.nanoTime());
  }

  @Override
  public void surfaceDestroyed(SurfaceHolder holder) {
    letGo();
  }

  void letGo() {
    if (surface == null) return;
    surface = null;
    told[0] = 0;
    if (!current()) return;
    Host.stopFrames();
    Host.next(Native.surface(0, null, 0, 0, 0, 0, 0, 0, 0));
  }

  void picture(long nanos) {
    if (surface == null || !current()) return;
    Display d = getDisplay();
    double rate = d == null ? 60 : d.getRefreshRate();
    Host.next(Native.picture(0, nanos / 1e9, 1 / rate));
  }

  @Override
  public WindowInsets onApplyWindowInsets(WindowInsets all) {
    if (edges.read(all)) again();
    return all;
  }

  @Override
  public boolean onTouchEvent(MotionEvent e) {
    if (!current()) return false;
    int n = fingers.read(e, scale());
    if (e.getActionMasked() == MotionEvent.ACTION_DOWN) Sound.back();
    if (n > 0) Host.next(Native.fingers(0, fingers.all, n, Keys.mods(e.getMetaState())));
    if (e.getActionMasked() == MotionEvent.ACTION_UP) performClick();
    return true;
  }

  @Override
  public boolean performClick() { // (For those who press by other means than a finger; the app has its own.)
    return super.performClick();
  }

  @Override
  public boolean onKeyDown(int code, KeyEvent e) {
    return key(code, e, e.getRepeatCount() > 0 ? 2 : 1) || super.onKeyDown(code, e);
  }

  @Override
  public boolean onKeyUp(int code, KeyEvent e) {
    return key(code, e, 0) || super.onKeyUp(code, e);
  }

  // What is no key of a keyboard (louder, "back") stays the system's.
  private boolean key(int code, KeyEvent e, int action) {
    if (!current() || e.isSystem()) return false;
    int key = Keys.of(code), typed = action == 0 ? 0 : e.getUnicodeChar();
    boolean text = typed >= 32 && typed != 127 && (typed & android.view.KeyCharacterMap.COMBINING_ACCENT) == 0;
    if (key < 0 && !text) return false;
    Host.next(Native.key(0, key, action, Keys.mods(e.getMetaState()), code, text ? new String(Character.toChars(typed)) : null));
    return true;
  }

  // --- The keyboard on the screen.

  // `anew`: the user tapped what they type into. One that is there already stays as it is; the system may have taken it away unheard.
  void keyboard(boolean up, boolean anew, boolean textChanged) {
    if (textChanged) typing.changed(getContext().getSystemService(InputMethodManager.class));
    if (up == keyboardUp) {
      if (up && anew && hasWindowFocus()) getContext().getSystemService(InputMethodManager.class).showSoftInput(this, 0);
      return;
    }
    keyboardUp = up;
    show();
  }

  // (A window without the input can't show one: asked again when it has it.)
  void focused() {
    if (keyboardUp) show();
  }

  private void show() {
    InputMethodManager all = getContext().getSystemService(InputMethodManager.class);
    if (!keyboardUp) {
      typing.gone();
      all.hideSoftInputFromWindow(getWindowToken(), 0);
      all.restartInput(this);
      return;
    }
    requestFocus();
    typing.fresh();
    all.restartInput(this);
    if (hasWindowFocus()) all.showSoftInput(this, 0);
  }

  @Override
  public boolean onCheckIsTextEditor() {
    return keyboardUp;
  }

  @Override
  public InputConnection onCreateInputConnection(EditorInfo info) {
    return keyboardUp ? typing.begin(info) : null;
  }
}
