// A keyboard's keys, by their places (USB's HID usages), as the codes of vui.h.
#import "host.h"

#include "../../../packages/platform/native/vui.h"

static const short keys[] = {
    [0x28] = 257, [0x29] = 256, [0x2A] = 259, [0x2B] = 258, [0x2C] = 32,  [0x2D] = 45,  [0x2E] = 61,  [0x2F] = 91,  [0x30] = 93,
    [0x31] = 92,  [0x32] = 92,  [0x33] = 59,  [0x34] = 39,  [0x35] = 96,  [0x36] = 44,  [0x37] = 46,  [0x38] = 47,  [0x39] = 280,
    [0x46] = 283, [0x47] = 281, [0x48] = 284, [0x49] = 260, [0x4A] = 268, [0x4B] = 266, [0x4C] = 261, [0x4D] = 269, [0x4E] = 267,
    [0x4F] = 262, [0x50] = 263, [0x51] = 264, [0x52] = 265, [0x53] = 282, [0x54] = 331, [0x55] = 332, [0x56] = 333, [0x57] = 334,
    [0x58] = 335, [0x62] = 320, [0x63] = 330, [0x64] = 161, [0x65] = 348, [0x67] = 336,
    [0xE0] = 341, [0xE1] = 340, [0xE2] = 342, [0xE3] = 343, [0xE4] = 345, [0xE5] = 344, [0xE6] = 346, [0xE7] = 347,
};

int32_t host_key(UIKeyboardHIDUsage usage) {
  long u = usage;
  if (u >= 0x04 && u <= 0x1D) return (int32_t)('A' + u - 0x04);
  if (u >= 0x1E && u <= 0x26) return (int32_t)('1' + u - 0x1E);
  if (u == 0x27) return '0';
  if (u >= 0x3A && u <= 0x45) return (int32_t)(290 + u - 0x3A); // F1 to F12
  if (u >= 0x59 && u <= 0x61) return (int32_t)(321 + u - 0x59); // 1 to 9 on the number pad
  return u >= 0 && u < (long)(sizeof keys / sizeof *keys) ? keys[u] : 0;
}

int32_t host_mods(UIKeyModifierFlags flags) {
  return (flags & UIKeyModifierShift ? 1 : 0) | (flags & UIKeyModifierControl ? 2 : 0) | (flags & UIKeyModifierAlternate ? 4 : 0) |
         (flags & UIKeyModifierCommand ? 8 : 0);
}

// As on a Mac, whose keyboards these are: with Option a word, with Command a line or the whole text. Of a shortcut (Command and a letter) the
// system makes copy:, paste: and the like by itself (text.m).
int32_t host_edit(int32_t key, int32_t mods) {
  int select = mods & 1 ? VUI_EDIT_SELECT : 0, word = mods & 4, line = mods & 8;
  switch (key) {
    case 263: return select | (line ? VUI_EDIT_LINE_START : word ? VUI_EDIT_WORD_LEFT : VUI_EDIT_LEFT);
    case 262: return select | (line ? VUI_EDIT_LINE_END : word ? VUI_EDIT_WORD_RIGHT : VUI_EDIT_RIGHT);
    case 265: return select | (line ? VUI_EDIT_DOCUMENT_START : word ? VUI_EDIT_PARAGRAPH_START : VUI_EDIT_UP);
    case 264: return select | (line ? VUI_EDIT_DOCUMENT_END : word ? VUI_EDIT_PARAGRAPH_END : VUI_EDIT_DOWN);
    case 268: return select | VUI_EDIT_DOCUMENT_START;
    case 269: return select | VUI_EDIT_DOCUMENT_END;
    case 266: return select | VUI_EDIT_PAGE_UP;
    case 267: return select | VUI_EDIT_PAGE_DOWN;
    case 261: return word ? VUI_EDIT_DELETE_WORD_FORWARD : VUI_EDIT_DELETE_FORWARD;
    case 259: return line ? VUI_EDIT_DELETE_LINE_START : word ? VUI_EDIT_DELETE_WORD_BACK : 0; // (alone it is the system's, as on its own keyboard)
    case 258: return mods & 1 ? VUI_EDIT_BACK_TAB : VUI_EDIT_TAB;
    case 256: return VUI_EDIT_CANCEL;
    default: return 0;
  }
}
