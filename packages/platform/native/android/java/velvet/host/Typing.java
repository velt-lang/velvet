// velvet/platform (internal), Android: what the keyboard on the screen says to the field that has the focus, and what it asks of it: letters,
// deleting, composing, the caret, and which keyboard it is. It answers from a text of its own, which is the program's (`Native.field`) with
// what was typed since. Of a secret field that text is empty, always: the keyboard is told that it is one, and finds nothing to read.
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
  private int start; // where in the program's whole text ours begins
  private int kind, flags;
  private final int[] numbers = new int[Native.FIELD_NUMBERS];
  // Which field the keyboard types into: another with each that is of another kind or text, and when the keyboard goes. A connection is
  // for the one it was made for; what it says later, as keyboards do from their own thread's queue, reaches nothing.
  private int field;

  Typing(HostView v) {
    view = v;
  }

  // The program's field in the place of what is here. Gives whether its text or its kind is another: then the keyboard begins anew.
  private boolean read() {
    String now = Native.field(0, numbers);
    if (now == null) {
      now = "";
      java.util.Arrays.fill(numbers, 0);
    }
    boolean other = kind != numbers[3] || flags != numbers[4] || start != numbers[0] || !now.contentEquals(text);
    start = numbers[0];
    kind = numbers[3];
    flags = numbers[4];
    if (other) {
      field++;
      text = Editable.Factory.getInstance().newEditable(now);
    } else {
      BaseInputConnection.removeComposingSpans(text);
    }
    int from = Math.max(0, Math.min(numbers[1] - start, text.length()));
    Selection.setSelection(text, from, Math.max(from, Math.min(numbers[2] - start, text.length())));
    return other;
  }

  void fresh() {
    read();
  }

  // The keyboard goes: nothing is typed into.
  void gone() {
    field++;
  }

  // The program changed the text, the caret or the field itself: what the keyboard thinks is there holds no longer.
  void changed(InputMethodManager all) {
    if (read()) all.restartInput(view);
    else all.updateSelection(view, Selection.getSelectionStart(text), Selection.getSelectionEnd(text), -1, -1);
  }

  private boolean secret() {
    return (flags & Native.FIELD_SECRET) != 0;
  }

  private boolean bare() {
    return (flags & Native.FIELD_BARE) != 0;
  }

  // A secret is a password to the keyboard whatever else it is: that alone keeps it from learning and suggesting it. (A secret that is
  // made now, FIELD_FRESH, is nothing else to a keyboard of Android's.)
  // What has no text of its own (FIELD_BARE) is told as a password that is seen, where it takes letters: the one kind that a keyboard
  // neither suggests for nor holds a word back of. Digits come one by one anyway.
  private int type() {
    boolean digits = kind == Native.KIND_NUMBER || kind == Native.KIND_CODE || kind == Native.KIND_DECIMAL;
    if (secret() && (digits || kind == Native.KIND_PHONE)) return InputType.TYPE_CLASS_NUMBER | InputType.TYPE_NUMBER_VARIATION_PASSWORD;
    if (secret()) return InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_PASSWORD | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS;
    if (digits) return InputType.TYPE_CLASS_NUMBER | (kind == Native.KIND_DECIMAL ? InputType.TYPE_NUMBER_FLAG_DECIMAL : 0);
    if (kind == Native.KIND_PHONE) return InputType.TYPE_CLASS_PHONE;
    if (bare()) return InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS;
    int type = InputType.TYPE_CLASS_TEXT | ((flags & Native.FIELD_LINES) != 0 ? InputType.TYPE_TEXT_FLAG_MULTI_LINE : 0);
    if (kind == Native.KIND_MAIL) return type | InputType.TYPE_TEXT_VARIATION_EMAIL_ADDRESS;
    if (kind == Native.KIND_ADDRESS) return type | InputType.TYPE_TEXT_VARIATION_URI;
    return kind == Native.KIND_TEXT ? type | InputType.TYPE_TEXT_FLAG_CAP_SENTENCES : type;
  }

  private int action() {
    if ((flags & Native.FIELD_GO) != 0) return EditorInfo.IME_ACTION_GO;
    if ((flags & Native.FIELD_FIND) != 0) return EditorInfo.IME_ACTION_SEARCH;
    if ((flags & Native.FIELD_SEND) != 0) return EditorInfo.IME_ACTION_SEND;
    if ((flags & Native.FIELD_NEXT) != 0) return EditorInfo.IME_ACTION_NEXT;
    if ((flags & Native.FIELD_DONE) != 0) return EditorInfo.IME_ACTION_DONE;
    return kind == Native.KIND_SEARCH ? EditorInfo.IME_ACTION_SEARCH : EditorInfo.IME_ACTION_NONE;
  }

  InputConnection begin(EditorInfo info) {
    info.inputType = type();
    info.imeOptions = EditorInfo.IME_FLAG_NO_FULLSCREEN | EditorInfo.IME_FLAG_NO_EXTRACT_UI | action();
    if (secret()) info.imeOptions |= EditorInfo.IME_FLAG_NO_PERSONALIZED_LEARNING;
    info.initialSelStart = Selection.getSelectionStart(text);
    info.initialSelEnd = Selection.getSelectionEnd(text);
    return new Connection(secret() || bare(), field);
  }

  // Each change is made in our text first, as the keyboard may ask for it at once, and then told. In a secret field it is told only:
  // nothing is made in a text here, there are no places, and deleting is a command.
  private final class Connection extends BaseInputConnection {
    private final boolean secret;
    private final int mine;
    private boolean composes; // in a secret field, where no text of ours says so
    private final Editable nothing = Editable.Factory.getInstance().newEditable("");

    Connection(boolean isSecret, int of) {
      super(view, true);
      secret = isSecret;
      mine = of;
    }

    // Whether this one's field is typed into no longer: then it changes nothing, tells nothing, and has nothing to read.
    private boolean late() {
      return mine != field;
    }

    @Override
    public Editable getEditable() {
      return late() || secret ? nothing : text;
    }

    // Places are ours here, and the program's when told; -1: none.
    private void tell(int what, String typed, int selected, int replaceFrom, int replaceTo) {
      int from = replaceFrom < 0 ? -1 : replaceFrom + start, to = replaceFrom < 0 ? -1 : replaceTo + start;
      if (view.current()) Host.next(Native.text(0, what, typed, selected, selected, -1, -1, from, to));
      view.getContext().getSystemService(InputMethodManager.class).updateSelection(view, Selection.getSelectionStart(text),
          Selection.getSelectionEnd(text), getComposingSpanStart(text), getComposingSpanEnd(text));
    }

    @Override
    public boolean commitText(CharSequence typed, int caret) {
      if (late()) return false;
      if (!secret) super.commitText(typed, caret);
      composes = false;
      tell(Native.TEXT_INSERT, typed.toString(), -1, -1, -1);
      return true;
    }

    @Override
    public boolean setComposingText(CharSequence typed, int caret) {
      if (late()) return false;
      if (!secret) super.setComposingText(typed, caret);
      composes = typed.length() > 0;
      tell(Native.TEXT_MARK, typed.toString(), typed.length(), -1, -1);
      return true;
    }

    @Override
    public boolean finishComposingText() {
      if (late()) return false;
      boolean composed = secret ? composes : getComposingSpanStart(text) >= 0;
      if (!secret) super.finishComposingText();
      composes = false;
      if (composed) tell(Native.TEXT_UNMARK, "", -1, -1, -1);
      return true;
    }

    // `before` and `after` the selection, which itself stays: two ranges, the later one first, so that the other holds.
    @Override
    public boolean deleteSurroundingText(int before, int after) {
      if (late()) return false;
      if (secret) return delete(before, after, 0);
      int from = Selection.getSelectionStart(text), to = Selection.getSelectionEnd(text);
      if (from < 0 || to < 0) return false;
      int first = Math.min(from, to), last = Math.max(from, to);
      int begin = Math.max(0, first - before), end = Math.min(text.length(), last + after);
      if (end > last) remove(last, end);
      if (begin < first) remove(begin, first);
      return true;
    }

    // Of a secret there is no text here to count in: the program's side finds the places (vui_host_delete).
    private boolean delete(int before, int after, int points) {
      if (view.current()) Host.next(Native.delete(0, Math.max(before, 0), Math.max(after, 0), points));
      return true;
    }

    private void remove(int from, int to) {
      text.delete(from, to);
      tell(Native.TEXT_INSERT, "", -1, from, to);
    }

    // The same, counted in whole characters: an emoji is two units of a text.
    @Override
    public boolean deleteSurroundingTextInCodePoints(int before, int after) {
      if (late()) return false;
      if (secret) return delete(before, after, 1);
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
      if (late()) return false;
      if (secret || from < 0 || to < 0 || from > text.length() || to > text.length()) return true;
      super.setSelection(from, to);
      if (view.current()) Host.next(Native.text(0, Native.TEXT_SELECT, "", from + start, to + start, -1, -1, -1, -1));
      return true;
    }

    private boolean edit(int what) {
      if (view.current()) Host.next(Native.edit(0, what));
      return true;
    }

    // Some keyboards send deleting and Return as keys, also where nothing of ours is before the caret: as in every secret field.
    @Override
    public boolean sendKeyEvent(KeyEvent e) {
      if (late()) return false;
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
      return !late() && edit(Native.EDIT_NEWLINE);
    }

    @Override
    public boolean performPrivateCommand(String action, Bundle data) {
      return false;
    }
  }
}
