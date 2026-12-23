// platform (internal): what native/common does with keys that edit and with the clipboard, on ghosts. In C while the
// package's events have neither. linux.test.velt builds and runs it with all of native/common and native/linux.
#include <stdio.h>
#include <string.h>

#include "../../native/common/common.h"

static int wrong;
#define HOLDS(what) ((what) ? (void)0 : (void)(wrong = 1, printf("line %d: not %s\n", __LINE__, #what)))

static vui_window *w;
static char told[2048];
// What came, up to now: "key", "edit <n>", "text <…>", "clipboard <…>" or "clipboard none".
static const char *all(void) {
  told[0] = 0;
  for (vui_event e; (e = vui_next_event()).kind;) {
    char *to = told + strlen(told);
    size_t room = sizeof told - strlen(told);
    if (e.kind == VUI_KEY) snprintf(to, room, "key; ");
    else if (e.kind == VUI_EDIT) snprintf(to, room, "edit %d; ", e.a);
    else if (e.kind == VUI_COMMIT) snprintf(to, room, "text %s; ", e.text);
    else if (e.kind == VUI_CLIPBOARD && e.a) snprintf(to, room, "clipboard %s; ", e.text);
    else if (e.kind == VUI_CLIPBOARD) snprintf(to, room, "clipboard none; ");
  }
  return told;
}
static int is(const char *what) {
  if (!strcmp(all(), what)) return 1;
  printf("  told %s\n", told);
  return 0;
}
static void press(int32_t key, int32_t mods, const char *text) { vui_told_key(w, vui_code_of(key), 1, mods, text); }

static double began;
static void quiet(vui_window *x) { (void)x; }
static vui_system silent; // a system whose clipboard nobody answers for
static int step;
static void turn(void *context) {
  (void)context;
  switch (step) {
    case 0: // the answer to two askings, after what was set
      if (strstr(all(), "clipboard")) {
        HOLDS(!strcmp(told, "clipboard a\nb\n\nc \xef\xbf\xbd.; clipboard a\nb\n\nc \xef\xbf\xbd.; "));
        silent = vui_ghosts;
        silent.ask_clipboard = quiet;
        w->on = &silent;
        began = vui_now();
        vui_window_ask_clipboard(w);
        vui_window_ask_clipboard(w);
        step = 1;
      }
      break;
    default: // nobody answered, and it came all the same; a late answer is nobody's
      if (strstr(all(), "clipboard")) {
        HOLDS(!strcmp(told, "clipboard none; clipboard none; "));
        HOLDS(vui_now() - began > 1 && vui_now() - began < 2);
        vui_told_clipboard(&silent, "late");
        HOLDS(is(""));
        vui_stop();
      }
  }
}

static void too_late(vui_window *none, int32_t n) {
  (void)none; (void)n;
  HOLDS(!"answered within 5 seconds");
  vui_stop();
}

int main(void) {
  vui_begin();
  vui_test_ghosts(1);
  w = vui_window_open("", 0, 0, 100, 100, 0);
  enum { SHIFT = 1, CONTROL = 2, ALT = 4, SUPER = 8, CAPS = 16, NUM = 32 };

  // Without a text input a key means nothing.
  press(263, 0, "");
  HOLDS(is("key; "));
  vui_window_set_text_input(w, 1, 0, 0, 1, 1, "", 0, 0, 0);
  press(263, 0, "");
  press(263, SHIFT | CONTROL, "");
  press('A', 0, "a");
  press(257, 0, "\r");
  press('Z', CONTROL, "\x1a");
  HOLDS(is("key; edit 1; key; edit 37; key; text a; key; edit 80; key; edit 99; "));
  vui_told_key(w, vui_code_of(263), 0, 0, "");
  HOLDS(is("key; ")); // let go

  static const struct {
    int32_t key, mods;
    const char *text;
    int32_t means;
  } table[] = {
      {262, 0, "", VUI_EDIT_RIGHT}, {265, SHIFT, "", VUI_EDIT_UP + VUI_EDIT_SELECT}, {264, NUM | CAPS, "", VUI_EDIT_DOWN},
      {262, CONTROL, "", VUI_EDIT_WORD_RIGHT}, {262, ALT, "", 0}, {262, SUPER, "", 0},
      {265, CONTROL, "", VUI_EDIT_PARAGRAPH_START}, {264, CONTROL | SHIFT, "", VUI_EDIT_PARAGRAPH_END + VUI_EDIT_SELECT},
      {268, 0, "", VUI_EDIT_LINE_START}, {269, SHIFT, "", VUI_EDIT_LINE_END + VUI_EDIT_SELECT},
      {268, CONTROL, "", VUI_EDIT_DOCUMENT_START}, {269, CONTROL | SHIFT, "", VUI_EDIT_DOCUMENT_END + VUI_EDIT_SELECT},
      {266, 0, "", VUI_EDIT_PAGE_UP}, {267, SHIFT, "", VUI_EDIT_PAGE_DOWN + VUI_EDIT_SELECT}, {266, CONTROL, "", 0},
      {259, 0, "\b", VUI_EDIT_DELETE_BACK}, {259, SHIFT, "\b", VUI_EDIT_DELETE_BACK},
      {259, CONTROL, "", VUI_EDIT_DELETE_WORD_BACK}, {259, CONTROL | SHIFT, "", VUI_EDIT_DELETE_LINE_START},
      {261, 0, "", VUI_EDIT_DELETE_FORWARD}, {261, CONTROL, "", VUI_EDIT_DELETE_WORD_FORWARD},
      {261, CONTROL | SHIFT, "", VUI_EDIT_DELETE_LINE_END},
      {261, SHIFT, "", VUI_EDIT_CUT}, {260, CONTROL, "", VUI_EDIT_COPY}, {260, SHIFT, "", VUI_EDIT_PASTE}, {260, 0, "", 0},
      {257, SHIFT, "", VUI_EDIT_NEWLINE}, {335, NUM, "", VUI_EDIT_NEWLINE}, {257, CONTROL, "", 0},
      {258, 0, "\t", VUI_EDIT_TAB}, {258, SHIFT, "", VUI_EDIT_BACK_TAB}, {258, CONTROL, "", 0}, {256, 0, "\x1b", VUI_EDIT_CANCEL},
      {'A', CONTROL, "", VUI_EDIT_SELECT_ALL}, {'C', CONTROL, "c", VUI_EDIT_COPY}, {'X', CONTROL | CAPS, "X", VUI_EDIT_CUT},
      {'V', CONTROL, "\x16", VUI_EDIT_PASTE}, {'Z', CONTROL | SHIFT, "Z", VUI_EDIT_REDO}, {'Y', CONTROL, "y", VUI_EDIT_REDO},
      {'C', 0, "c", 0}, {'C', CONTROL | ALT, "c", 0}, {'C', CONTROL | SHIFT, "C", 0},
      // By the letter: a German keyboard has Z where Y is here, a French one A at Q; a Russian one has none.
      {'Y', CONTROL, "z", VUI_EDIT_UNDO}, {'Z', CONTROL, "y", VUI_EDIT_REDO}, {'Q', CONTROL, "\x01", VUI_EDIT_SELECT_ALL},
      {'A', CONTROL, "q", 0}, {'C', CONTROL, "\xd1\x81", VUI_EDIT_COPY}, {'V', CONTROL, ".", 0}, {'/', CONTROL, "z", VUI_EDIT_UNDO},
      // The number pad moves without Num Lock.
      {324, 0, "", VUI_EDIT_LEFT}, {324, NUM, "4", 0}, {327, SHIFT, "", VUI_EDIT_LINE_START + VUI_EDIT_SELECT},
      {321, CONTROL, "", VUI_EDIT_DOCUMENT_END}, {330, 0, "", VUI_EDIT_DELETE_FORWARD}, {325, 0, "", 0},
      // A key that types something, whichever it says it is.
      {256, 0, "a", 0}, {259, 0, "\x7f", VUI_EDIT_DELETE_BACK},
  };
  for (size_t i = 0; i < sizeof table / sizeof *table; i++) {
    int32_t means = vui_edit_of(table[i].key, table[i].mods, table[i].text);
    if (means == table[i].means) continue;
    wrong = 1;
    printf("key %d with %d and \"%s\" means %d, not %d\n", table[i].key, table[i].mods, table[i].text, means, table[i].means);
  }

  vui_clipboard_set("old");
  vui_clipboard_set("a\r\nb\r\rc \xff.");
  vui_window_ask_clipboard(w);
  vui_window_ask_clipboard(w);
  HOLDS(is("")); // never at once
  vui_after(5, NULL, too_late, 0);
  vui_run(turn, NULL);
  vui_window_close(w);
  vui_end();
  return wrong;
}
