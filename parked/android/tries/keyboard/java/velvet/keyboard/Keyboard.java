// parked/android (not part of the product): a keyboard for the screen that types what a broadcast tells it, for an emulator's system without one:
// am broadcast -a velvet.keyboard.DO --es what commit|compose|finish|delete|select|key|action [--es text …] [--ei a n] [--ei b n]
package velvet.keyboard;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.graphics.Color;
import android.inputmethodservice.InputMethodService;
import android.util.Log;
import android.view.View;
import android.view.ViewGroup;
import android.view.inputmethod.InputConnection;
import android.widget.FrameLayout;

public class Keyboard extends InputMethodService {
  private final BroadcastReceiver told = new BroadcastReceiver() {
    @Override
    public void onReceive(Context c, Intent i) {
      InputConnection to = getCurrentInputConnection();
      if (to == null) {
        Log.i("velvet", "keyboard: nothing to type into");
        return;
      }
      String what = i.getStringExtra("what"), text = i.getStringExtra("text");
      int a = i.getIntExtra("a", 0), b = i.getIntExtra("b", 0);
      boolean done = false;
      switch (what) {
        case "commit": done = to.commitText(text, 1); break;
        case "compose": done = to.setComposingText(text, 1); break;
        case "finish": done = to.finishComposingText(); break;
        case "delete": done = to.deleteSurroundingText(a, b); break;
        case "select": done = to.setSelection(a, b); break;
        case "key": sendDownUpKeyEvents(a); done = true; break;
        case "action": done = to.performEditorAction(a); break;
        default: break;
      }
      // What is before the caret, as the field says it: how long alone.
      CharSequence before = to.getTextBeforeCursor(100, 0);
      Log.i("velvet", "keyboard: " + what + " " + done + ", before the caret " + (before == null ? -1 : before.length()));
    }
  };

  @Override
  public void onCreate() {
    super.onCreate();
    registerReceiver(told, new IntentFilter("velvet.keyboard.DO")); // (Android 14 would ask whether others may send it)
  }

  @Override
  public void onDestroy() {
    unregisterReceiver(told);
    super.onDestroy();
  }

  @Override
  public View onCreateInputView() {
    View v = new View(this);
    v.setBackgroundColor(Color.DKGRAY);
    FrameLayout all = new FrameLayout(this);
    int high = Math.round(250 * getResources().getDisplayMetrics().density);
    all.addView(v, new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, high));
    return all;
  }

  @Override
  public boolean onEvaluateFullscreenMode() {
    return false;
  }

  @Override
  public boolean onEvaluateInputViewShown() {
    return true; // also with a real keyboard, as an emulator says it has one
  }
}
