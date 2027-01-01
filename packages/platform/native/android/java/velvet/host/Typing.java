// velvet/platform (internal), Android: what the keyboard on the screen says to the field that has the focus, and what it asks of it. A first one,
// for letters, deleting and composing. It answers from a text of its own, which holds what was typed since the field got the focus; the
// copy that is the app's own text (native/common) takes its place.
package velvet.host;

import android.os.Bundle;
import android.text.Editable;
import android.text.InputType;
import android.text.Selection;
import android.view.KeyEvent;
import android.view.inputmethod.BaseInputConnection;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputConnection;
import android.view.inputmethod.InputMethodManager;

final class Typing {
  private final HostView view;
  private Editable text = Editable.Factory.getInstance().newEditable("");

  Typing(HostView v) {
    view = v;
  }

  void fresh() {
    text = Editable.Factory.getInstance().newEditable("");
    Selection.setSelection(text, 0);
  }

  // The app changed the text or the caret itself: what the keyboard thinks is there holds no longer.
  void changed(InputMethodManager all) {
    fresh();
    all.restartInput(view);
  }

  InputConnection begin(EditorInfo info) {
    info.inputType = InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_MULTI_LINE;
    info.imeOptions = EditorInfo.IME_FLAG_NO_FULLSCREEN | EditorInfo.IME_FLAG_NO_EXTRACT_UI | EditorInfo.IME_ACTION_NONE;
    info.initialSelStart = Selection.getSelectionStart(text);
    info.initialSelEnd = Selection.getSelectionEnd(text);
    return new Connection();
  }

  // Each change is made in our text first, as the keyboard may ask for it at once, and then told.
  private final class Connection extends BaseInputConnection {
    Connection() {
      super(view, true);
    }

    @Override
    public Editable getEditable() {
      return text;
    }

    private void tell(int what, String typed, int selected, int replaceFrom, int replaceTo) {
      if (view.current()) Host.next(Native.text(0, what, typed, selected, selected, -1, -1, replaceFrom, replaceTo));
      view.getContext().getSystemService(InputMethodManager.class).updateSelection(view, Selection.getSelectionStart(text),
          Selection.getSelectionEnd(text), getComposingSpanStart(text), getComposingSpanEnd(text));
    }

    @Override
    public boolean commitText(CharSequence typed, int caret) {
      super.commitText(typed, caret);
      tell(Native.TEXT_INSERT, typed.toString(), -1, -1, -1);
      return true;
    }

    @Override
    public boolean setComposingText(CharSequence typed, int caret) {
      super.setComposingText(typed, caret);
      tell(Native.TEXT_MARK, typed.toString(), typed.length(), -1, -1);
      return true;
    }

    @Override
    public boolean finishComposingText() {
      boolean composed = getComposingSpanStart(text) >= 0;
      super.finishComposingText();
      if (composed) tell(Native.TEXT_UNMARK, "", -1, -1, -1);
      return true;
    }

    // `before` and `after` the selection, which itself stays: two ranges, the later one first, so that the other holds.
    @Override
    public boolean deleteSurroundingText(int before, int after) {
      int from = Selection.getSelectionStart(text), to = Selection.getSelectionEnd(text);
      if (from < 0 || to < 0) return false;
      int first = Math.min(from, to), last = Math.max(from, to);
      int start = Math.max(0, first - before), end = Math.min(text.length(), last + after);
      if (end > last) remove(last, end);
      if (start < first) remove(start, first);
      return true;
    }

    private void remove(int from, int to) {
      text.delete(from, to);
      tell(Native.TEXT_INSERT, "", -1, from, to);
    }

    // The same, counted in whole characters: an emoji is two units of a text.
    @Override
    public boolean deleteSurroundingTextInCodePoints(int before, int after) {
      int from = Math.min(Selection.getSelectionStart(text), Selection.getSelectionEnd(text));
      int to = Math.max(Selection.getSelectionStart(text), Selection.getSelectionEnd(text));
      if (from < 0) return false;
      int b = Math.min(before, Character.codePointCount(text, 0, from));
      int a = Math.min(after, Character.codePointCount(text, to, text.length()));
      return deleteSurroundingText(from - Character.offsetByCodePoints(text, from, -b),
          Character.offsetByCodePoints(text, to, a) - to);
    }

    @Override
    public boolean setSelection(int from, int to) {
      if (from < 0 || to < 0 || from > text.length() || to > text.length()) return true;
      super.setSelection(from, to);
      if (view.current()) Host.next(Native.text(0, Native.TEXT_SELECT, "", from, to, -1, -1, -1, -1));
      return true;
    }

    private boolean edit(int what) {
      if (view.current()) Host.next(Native.edit(0, what));
      return true;
    }

    // Some keyboards send deleting and Return as keys, also where nothing of ours is before the caret.
    @Override
    public boolean sendKeyEvent(KeyEvent e) {
      int code = e.getKeyCode();
      boolean down = e.getAction() == KeyEvent.ACTION_DOWN;
      if (code == KeyEvent.KEYCODE_DEL || code == KeyEvent.KEYCODE_FORWARD_DEL) {
        if (!down) return true;
        boolean back = code == KeyEvent.KEYCODE_DEL;
        int from = Selection.getSelectionStart(text), to = Selection.getSelectionEnd(text);
        if (from != to) remove(Math.min(from, to), Math.max(from, to));
        else if (back ? from > 0 : to < text.length()) deleteSurroundingTextInCodePoints(back ? 1 : 0, back ? 0 : 1);
        else edit(back ? Native.EDIT_DELETE_BACK : Native.EDIT_DELETE_FORWARD);
        return true;
      }
      if (code == KeyEvent.KEYCODE_ENTER) return !down || edit(Native.EDIT_NEWLINE);
      return super.sendKeyEvent(e);
    }

    @Override
    public boolean performEditorAction(int action) {
      return edit(Native.EDIT_NEWLINE);
    }

    @Override
    public boolean performPrivateCommand(String action, Bundle data) {
      return false;
    }
  }
}
