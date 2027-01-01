// platform (tests), Android: a keyboard for the screen that types what a broadcast tells it, for an emulator's system without one:
// am broadcast -a velvet.keyboard.DO --es what commit|compose|finish|delete|points|select|key|action|hold [--es text …] [--ei a n] [--ei b n]
// `hold` keeps the field's connection of that moment, and `--ez late true` says the next thing to that one, as a keyboard does that is slow.
// `take` takes the sound from the app in front as another app does (a: 1 for good, 2 for a while, as a call), and `give` gives it back.
// It writes into the log what kind of field it is given, in numbers, and never a text.
package velvet.keyboard;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.graphics.Color;
import android.inputmethodservice.InputMethodService;
import android.media.AudioFocusRequest;
import android.media.AudioManager;
import android.util.Log;
import android.view.View;
import android.view.ViewGroup;
import android.view.inputmethod.InputConnection;
import android.widget.FrameLayout;

public class Keyboard extends InputMethodService {
  private final BroadcastReceiver told = new BroadcastReceiver() {
    @Override
    public void onReceive(Context c, Intent i) {
      if (sounds(i.getStringExtra("what"), i.getIntExtra("a", 0))) return;
      InputConnection to = i.getBooleanExtra("late", false) ? held : getCurrentInputConnection();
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
        case "points": done = to.deleteSurroundingTextInCodePoints(a, b); break;
        case "hold": held = to; done = true; break;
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

  private InputConnection held;
  private AudioFocusRequest sound;

  private boolean sounds(String what, int how) {
    AudioManager all = getSystemService(AudioManager.class);
    if (what.equals("take")) {
      sound = new AudioFocusRequest.Builder(how).setOnAudioFocusChangeListener(change -> {}).build();
      Log.i("velvet", "keyboard: take " + (all.requestAudioFocus(sound) == AudioManager.AUDIOFOCUS_REQUEST_GRANTED));
      return true;
    }
    if (!what.equals("give") || sound == null) return false;
    Log.i("velvet", "keyboard: give " + (all.abandonAudioFocusRequest(sound) == AudioManager.AUDIOFOCUS_REQUEST_GRANTED));
    sound = null;
    return true;
  }

  @Override
  public void onStartInput(android.view.inputmethod.EditorInfo info, boolean again) {
    super.onStartInput(info, again);
    int kind = info.inputType & android.text.InputType.TYPE_MASK_VARIATION;
    boolean password = (info.inputType & android.text.InputType.TYPE_MASK_CLASS) == android.text.InputType.TYPE_CLASS_TEXT
        && kind == android.text.InputType.TYPE_TEXT_VARIATION_PASSWORD;
    boolean learns = (info.imeOptions & android.view.inputmethod.EditorInfo.IME_FLAG_NO_PERSONALIZED_LEARNING) == 0;
    Log.i("velvet", "keyboard: a field, password " + password + ", learns " + learns + ", type " + info.inputType);
  }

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
