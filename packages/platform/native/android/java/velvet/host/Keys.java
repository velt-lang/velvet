// velvet/platform (internal), Android: the keys of a real keyboard as vui.h counts them, by their place on a US keyboard.
package velvet.host;

import android.view.KeyEvent;

final class Keys {
  private Keys() {}

  private static final int[][] others = {
    {KeyEvent.KEYCODE_SPACE, 32}, {KeyEvent.KEYCODE_APOSTROPHE, 39}, {KeyEvent.KEYCODE_COMMA, 44}, {KeyEvent.KEYCODE_MINUS, 45},
    {KeyEvent.KEYCODE_PERIOD, 46}, {KeyEvent.KEYCODE_SLASH, 47}, {KeyEvent.KEYCODE_SEMICOLON, 59}, {KeyEvent.KEYCODE_EQUALS, 61},
    {KeyEvent.KEYCODE_LEFT_BRACKET, 91}, {KeyEvent.KEYCODE_BACKSLASH, 92}, {KeyEvent.KEYCODE_RIGHT_BRACKET, 93},
    {KeyEvent.KEYCODE_GRAVE, 96}, {KeyEvent.KEYCODE_ESCAPE, 256}, {KeyEvent.KEYCODE_ENTER, 257}, {KeyEvent.KEYCODE_TAB, 258},
    {KeyEvent.KEYCODE_DEL, 259}, {KeyEvent.KEYCODE_INSERT, 260}, {KeyEvent.KEYCODE_FORWARD_DEL, 261},
    {KeyEvent.KEYCODE_DPAD_RIGHT, 262}, {KeyEvent.KEYCODE_DPAD_LEFT, 263}, {KeyEvent.KEYCODE_DPAD_DOWN, 264},
    {KeyEvent.KEYCODE_DPAD_UP, 265}, {KeyEvent.KEYCODE_PAGE_UP, 266}, {KeyEvent.KEYCODE_PAGE_DOWN, 267},
    {KeyEvent.KEYCODE_MOVE_HOME, 268}, {KeyEvent.KEYCODE_MOVE_END, 269}, {KeyEvent.KEYCODE_SHIFT_LEFT, 340},
    {KeyEvent.KEYCODE_CTRL_LEFT, 341}, {KeyEvent.KEYCODE_ALT_LEFT, 342}, {KeyEvent.KEYCODE_META_LEFT, 343},
    {KeyEvent.KEYCODE_SHIFT_RIGHT, 344}, {KeyEvent.KEYCODE_CTRL_RIGHT, 345}, {KeyEvent.KEYCODE_ALT_RIGHT, 346},
    {KeyEvent.KEYCODE_META_RIGHT, 347},
  };

  static int of(int code) { // -1: none that we name
    if (code >= KeyEvent.KEYCODE_A && code <= KeyEvent.KEYCODE_Z) return 65 + code - KeyEvent.KEYCODE_A;
    if (code >= KeyEvent.KEYCODE_0 && code <= KeyEvent.KEYCODE_9) return 48 + code - KeyEvent.KEYCODE_0;
    if (code >= KeyEvent.KEYCODE_F1 && code <= KeyEvent.KEYCODE_F12) return 290 + code - KeyEvent.KEYCODE_F1;
    for (int[] k : others) if (k[0] == code) return k[1];
    return -1;
  }

  static int mods(int meta) {
    return ((meta & KeyEvent.META_SHIFT_ON) != 0 ? 1 : 0) | ((meta & KeyEvent.META_CTRL_ON) != 0 ? 2 : 0)
        | ((meta & KeyEvent.META_ALT_ON) != 0 ? 4 : 0) | ((meta & KeyEvent.META_META_ON) != 0 ? 8 : 0)
        | ((meta & KeyEvent.META_CAPS_LOCK_ON) != 0 ? 16 : 0) | ((meta & KeyEvent.META_NUM_LOCK_ON) != 0 ? 32 : 0);
  }
}
