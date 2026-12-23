// What a key means to whoever edits text (vui.h's VUI_EDIT_…), as Windows and the desktops of Linux have it. AppKit
// tells it by itself on macOS.
#include "common.h"

enum { SHIFT = 1, CONTROL = 2, NUM_LOCK = 32, MODIFIERS = SHIFT | VUI_SHORTCUT };
// The number pad's 0 to 9 and its point, without Num Lock: Insert, End, Down …
static const short pad[] = {260, 269, 264, 267, 263, 0, 262, 268, 265, 266, 261};

static const struct {
  short key;
  char mods;
  short means;
} keys[] = {
    {263, 0, VUI_EDIT_LEFT},
    {263, CONTROL, VUI_EDIT_WORD_LEFT},
    {262, 0, VUI_EDIT_RIGHT},
    {262, CONTROL, VUI_EDIT_WORD_RIGHT},
    {265, 0, VUI_EDIT_UP},
    {265, CONTROL, VUI_EDIT_PARAGRAPH_START},
    {264, 0, VUI_EDIT_DOWN},
    {264, CONTROL, VUI_EDIT_PARAGRAPH_END},
    {268, 0, VUI_EDIT_LINE_START},
    {268, CONTROL, VUI_EDIT_DOCUMENT_START},
    {269, 0, VUI_EDIT_LINE_END},
    {269, CONTROL, VUI_EDIT_DOCUMENT_END},
    {266, 0, VUI_EDIT_PAGE_UP},
    {267, 0, VUI_EDIT_PAGE_DOWN},
    // From here on Shift is one of the key's own, and selects nothing.
    {259, 0, VUI_EDIT_DELETE_BACK},
    {259, SHIFT, VUI_EDIT_DELETE_BACK},
    {259, CONTROL, VUI_EDIT_DELETE_WORD_BACK},
    {259, CONTROL | SHIFT, VUI_EDIT_DELETE_LINE_START},
    {261, 0, VUI_EDIT_DELETE_FORWARD},
    {261, SHIFT, VUI_EDIT_CUT},
    {261, CONTROL, VUI_EDIT_DELETE_WORD_FORWARD},
    {261, CONTROL | SHIFT, VUI_EDIT_DELETE_LINE_END},
    {260, CONTROL, VUI_EDIT_COPY},
    {260, SHIFT, VUI_EDIT_PASTE},
    {257, 0, VUI_EDIT_NEWLINE},
    {257, SHIFT, VUI_EDIT_NEWLINE},
    {258, 0, VUI_EDIT_TAB},
    {258, SHIFT, VUI_EDIT_BACK_TAB},
    {256, 0, VUI_EDIT_CANCEL},
    {'A', CONTROL, VUI_EDIT_SELECT_ALL},
    {'C', CONTROL, VUI_EDIT_COPY},
    {'X', CONTROL, VUI_EDIT_CUT},
    {'V', CONTROL, VUI_EDIT_PASTE},
    {'Z', CONTROL, VUI_EDIT_UNDO},
    {'Z', CONTROL | SHIFT, VUI_EDIT_REDO},
    {'Y', CONTROL, VUI_EDIT_REDO},
};

// The letter a key gives in the user's layout: Control and Z undoes where Z is printed. The systems give a letter with
// Control as itself or as a control character. A layout without Latin letters has them by place.
static int32_t letter_of(int32_t key, const char *text) {
  char c = text ? text[0] : 0;
  if (c >= 1 && c <= 26) return 'A' + c - 1;
  if (c >= 'a' && c <= 'z') return c - 'a' + 'A';
  if (c >= 'A' && c <= 'Z') return c;
  return c > 0 && key >= 'A' && key <= 'Z' ? 0 : key; // a comma where the US keyboard has a letter
}

int32_t vui_edit_of(int32_t key, int32_t mods, const char *text) {
  if (key == 335) key = 257; // the pad's Enter
  if (key >= 320 && key <= 330 && !(mods & NUM_LOCK)) key = pad[key - 320];
  mods &= MODIFIERS;
  // A keyboard on the screen may send its letters by any key.
  uint8_t first = text ? (uint8_t)text[0] : 0;
  if (!(mods & CONTROL) && first >= 0x20 && first != 0x7F) return 0;
  if (mods & CONTROL && key < 256) key = letter_of(key, text);
  for (size_t i = 0; i < sizeof keys / sizeof *keys; i++) {
    if (keys[i].key != key) continue;
    int moves = keys[i].means < VUI_EDIT_SELECT;
    if (keys[i].mods == mods) return keys[i].means;
    if (moves && (keys[i].mods | SHIFT) == mods) return keys[i].means + VUI_EDIT_SELECT;
  }
  return 0;
}
