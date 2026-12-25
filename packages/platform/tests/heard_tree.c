// The tree that a screen reader hears (native/common/heard.c), by itself: random updates give the same tree as one given
// whole, each node's skin is let go of once, what is live is spoken, and bytes that don't fit are refused. It says nothing
// when all is well. tests/heard_tree.test.velt builds it, with the compiler's checks of addresses where it has them.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../native/common/heard_table.h"
#include "heard_bytes.h"

static void check(int fine, const char *what, unsigned seed) {
  if (fine) return;
  printf("FAILED %s, seed %u\n", what, seed);
  exit(1);
}
static unsigned state;
static unsigned below(unsigned n) {
  state = state * 1103515245u + 12345u;
  return (state >> 16) % n;
}

// A tree as a program has it: node i has the id i + 1, the higher ones are in lower ones or away.
enum { MOST = 60 };
static struct {
  int there, parent; // -1: the root
  unsigned says;
  int dirty;
} model[MOST];

static void put_node(bytes *b, int i) {
  static const char *const words[] = {"", "Save", "a \"b\"", "\xF0\x9F\x98\x80!", "one\ntwo"};
  unsigned says = model[i].says;
  size_t start = b->length;
  heard_node n = {.id = i + 1, .role = says % HEARD_ROLE_COUNT, .x = says % 7, .y = says % 11, .width = 50, .height = 20};
  if (n.role == HEARD_ROLE_none) n.role = HEARD_ROLE_log;
  n.states = says % 4 << HEARD_CHECKED | says % 3 << HEARD_EXPANDED | says % 3 << HEARD_LIVE;
  put(b, &n, sizeof n);
  const char *label = words[says % 5], *text = words[says / 5 % 5];
  uint32_t many[2] = {0, 0};
  int64_t in[MOST];
  if (*label) n.parts |= HEARD_LABEL, put_text(b, label);
  if (says % 4 == 0) {
    double v = says / 8.0;
    n.parts |= HEARD_VALUE;
    put(b, &v, 8);
  }
  for (int k = 0; k < MOST; k++) {
    if (model[k].there && model[k].parent == i) in[many[0]++] = k + 1;
  }
  if (many[0]) n.parts |= HEARD_CHILDREN, put(b, many, 8), put(b, in, 8 * many[0]);
  if (says % 6 == 0) {
    int64_t by = says % MOST + 1; // that may be itself, or not there
    many[0] = 1;
    n.parts |= HEARD_LABELLED_BY;
    put(b, many, 8);
    put(b, &by, 8);
  }
  if (*text) n.parts |= HEARD_TEXT, put_text(b, text);
  n.size = (uint32_t)(b->length - start);
  memcpy(b->all + start, &n, sizeof n);
}
static bytes *update(int whole, const int64_t *gone, uint32_t many, int64_t focus) {
  bytes *b = calloc(1, sizeof *b);
  heard_update u = {.version = HEARD_VERSION, .gone = many, .root = 1, .focus = focus};
  put(b, &u, sizeof u);
  for (int i = 0; i < MOST; i++) {
    if (!model[i].there || !(whole || model[i].dirty)) continue;
    put_node(b, i);
    u.nodes++;
  }
  put(b, gone, 8 * many);
  memcpy(b->all, &u, sizeof u);
  return b;
}

static int skins, spoken;
static void told(void *context, int64_t id, uint32_t changes, void **skin) {
  if (!skin) return;
  if (changes & HEARD_IS_NEW) *skin = malloc(1), skins++;
  if (changes & HEARD_IS_GONE) {
    free(heard_name(context, id)); // it is all there yet
    free(*skin), skins--;
  }
}
static void speak(void *context, const char *text, int urgent) {
  (void)context, (void)urgent;
  spoken += *text != 0;
}
static int inside(int i, int top) {
  while (i >= 0 && i != top) i = model[i].parent;
  return i == top;
}
static uint32_t end(int i, int64_t *gone, uint32_t many) {
  for (int k = 0; k < MOST; k++) {
    if (model[k].there && model[k].parent == i) many = end(k, gone, many);
  }
  model[i].there = 0;
  gone[many++] = i + 1;
  return many;
}

static void follow(unsigned seed) {
  state = seed;
  memset(model, 0, sizeof model);
  model[0].there = model[0].dirty = 1;
  model[0].parent = -1;
  heard_tree *t = heard_open();
  for (int round = 0; round < 60; round++) {
    int64_t gone[MOST];
    uint32_t many = 0;
    for (unsigned k = below(6); k > 0; k--) {
      int i = 1 + (int)below(MOST - 1), to = (int)below(MOST);
      if (!model[i].there && model[to].there && i != to) {
        int is_gone = 0; // an id that went in this update doesn't come back in it
        for (uint32_t g = 0; g < many; g++) is_gone |= gone[g] == i + 1;
        if (is_gone) continue;
        model[i].there = model[i].dirty = model[to].dirty = 1;
        model[i].parent = to;
        model[i].says = below(9999);
      } else if (model[i].there && model[to].there && !inside(to, i)) {
        model[model[i].parent].dirty = model[to].dirty = 1;
        model[i].parent = to;
      } else if (model[i].there && below(3) == 0) {
        model[model[i].parent].dirty = 1;
        many = end(i, gone, many);
      } else if (model[i].there) {
        model[i].says = below(9999);
        model[i].dirty = 1;
      }
    }
    // One that came and went at once was never told.
    uint32_t told_of = 0;
    for (uint32_t g = 0; g < many; g++) {
      if (heard_get(t, gone[g])) gone[told_of++] = gone[g];
    }
    int count = 0, focus = (int)below(MOST);
    for (int i = 0; i < MOST; i++) count += model[i].there;
    int64_t focused = model[focus].there ? focus + 1 : 0;
    bytes *b = update(0, gone, told_of, focused), *all = update(1, NULL, 0, focused);
    check(heard_take(t, b->all, b->length, told, speak, t), "an update is taken", seed);
    heard_tree *anew = heard_open();
    heard_take(anew, all->all, all->length, NULL, NULL, NULL);
    check((int)heard_size(t) == count && skins == count, "all are there", seed);
    char *a = heard_lines(t), *c = heard_lines(anew), *d = heard_boxes(t), *e = heard_boxes(anew);
    check(!strcmp(a, c) && !strcmp(d, e), "as one made anew", seed);
    int64_t hit = heard_at(t, below(100), below(100));
    check(!hit || heard_get(t, hit), "a hit is there", seed);
    free(a), free(c), free(d), free(e), free(b), free(all);
    heard_close(anew, NULL, NULL);
    for (int i = 0; i < MOST; i++) model[i].dirty = 0;
  }
  heard_close(t, told, t);
  check(skins == 0, "every skin is let go of", seed);
}

static char last[200];
static void note(void *context, const char *text, int urgent) {
  (void)context;
  size_t had = strlen(last);
  snprintf(last + had, sizeof last - had, "%s%s;", urgent ? "!" : "", text);
}
static void send(heard_tree *t, bytes *b, uint32_t nodes, const char *said, const char *what) {
  heard_update u = {.version = HEARD_VERSION, .nodes = nodes, .root = 1};
  memcpy(b->all, &u, sizeof u);
  last[0] = 0;
  check(heard_take(t, b->all, b->length, NULL, note, NULL), what, 0);
  if (strcmp(last, said)) printf("said \"%s\", not \"%s\"\n", last, said);
  check(!strcmp(last, said), what, 0);
  memset(b, 0, sizeof *b);
  b->length = sizeof u;
}
// A field of two paragraphs, selected from the first to one in the second; then to one that isn't there.
static void selects(void) {
  heard_tree *t = heard_open();
  for (int there = 1; there >= 0; there--) {
    static bytes b;
    memset(&b, 0, sizeof b);
    b.length = sizeof(heard_update);
    one(&b, 1, HEARD_ROLE_textbox, 0, NULL, (int64_t[]){2, 3}, 2);
    heard_node *n = (heard_node *)(b.all + sizeof(heard_update));
    heard_selection s = {.anchor = 2, .caret = there ? 3 : 4, .anchor_at = 1, .caret_at = 2};
    n->parts |= HEARD_SELECTION;
    put(&b, &s, sizeof s);
    n->size += sizeof s;
    one(&b, 2, HEARD_ROLE_paragraph, 0, "\xF0\x9F\x98\x80!", NULL, 0);
    one(&b, 3, HEARD_ROLE_paragraph, 0, "two", NULL, 0);
    send(t, &b, 3, "", "a field is taken");
    long from = -7, to = -7;
    int has = heard_selected(t, 1, &from, &to);
    if (there) check(has && from == 1 && to == 6, "the selection, over both", 0);
    else check(!has && from == -7 && to == -7, "none to a paragraph that isn't there", 0);
  }
  heard_close(t, NULL, NULL);
}
static int is(heard_range r, long from, long to) { return r.from == from && r.to == to; }
static void box_is(heard_tree *t, long from, long to, uint32_t lines, const double *all, const char *what) {
  uint32_t many;
  double *boxes = heard_range_boxes(t, 1, (heard_range){from, to}, &many);
  check(many == lines && !memcmp(boxes, all, 4 * lines * sizeof *all), what, 0);
  free(boxes);
}
// "ab \U0001F600 cd" on two lines, wrapped after the emoji's space, then "", then "xy".
static void reads(void) {
  heard_tree *t = heard_open();
  static bytes b;
  memset(&b, 0, sizeof b);
  b.length = sizeof(heard_update);
  one(&b, 1, HEARD_ROLE_textbox, 0, NULL, (int64_t[]){2, 3, 4}, 3);
  paragraph(&b, 2, 0, "ab \xF0\x9F\x98\x80 cd", (int32_t[]){0, 1, 2, 3, 5, 6, 7}, 7, (int32_t[]){0, 6}, 2, (int32_t[]){0, 6}, 2);
  paragraph(&b, 3, 40, "", NULL, 0, NULL, 0, (int32_t[]){0}, 1);
  paragraph(&b, 4, 60, "xy", (int32_t[]){0, 1}, 2, (int32_t[]){0}, 1, (int32_t[]){0}, 1);
  send(t, &b, 4, "", "a field with lines is taken");
  check(heard_length(t, 1) == 12, "its length", 0);
  check(is(heard_unit_at(t, 1, 4, HEARD_LETTER), 3, 5), "a letter of two", 0);
  check(is(heard_unit_at(t, 1, 8, HEARD_LETTER), 8, 9), "a newline is a letter", 0);
  check(is(heard_unit_at(t, 1, 12, HEARD_LETTER), 12, 12), "nothing behind the end", 0);
  check(is(heard_unit_at(t, 1, 99, HEARD_LINE), 10, 12), "beyond it the last line", 0);
  check(is(heard_unit_at(t, 1, 3, HEARD_WORD), 0, 6) && is(heard_unit_at(t, 1, 7, HEARD_WORD), 6, 8), "words", 0);
  check(is(heard_unit_at(t, 1, 5, HEARD_LINE), 0, 6) && is(heard_unit_at(t, 1, 6, HEARD_LINE), 6, 9), "lines", 0);
  check(is(heard_unit_at(t, 1, 9, HEARD_LINE), 9, 10), "an empty line has its newline", 0);
  check(is(heard_unit_at(t, 1, 7, HEARD_PARAGRAPH), 0, 9), "a paragraph", 0);
  for (long line = 0; line < 4; line++) {
    static const long begins[] = {0, 6, 9, 10, 12};
    heard_range r;
    check(heard_line_range(t, 1, line, &r) && is(r, begins[line], begins[line + 1]), "a line by its number", 0);
    check(heard_line_number(t, 1, begins[line]) == line, "and its number", 0);
  }
  heard_range none;
  check(!heard_line_range(t, 1, 4, &none) && !heard_line_range(t, 1, -1, &none), "no fifth line", 0);
  char *s = heard_text_in(t, 1, (heard_range){1, 11}), *half = heard_text_in(t, 1, (heard_range){4, 6});
  check(!strcmp(s, "b \xF0\x9F\x98\x80 cd\n\nx"), "the text in a range", 0);
  check(!strcmp(half, "\xF0\x9F\x98\x80 "), "a letter isn't cut", 0);
  free(s), free(half);
  // Backwards within a paragraph, from one to another, and from beyond the end.
  static const heard_range wrong_way[] = {{5, 4}, {7, 0}, {11, 3}, {99, 1}, {5, -1}};
  for (int i = 0; i < 5; i++) {
    char *nothing = heard_text_in(t, 1, wrong_way[i]);
    check(!*nothing, "no text in a range that runs backwards", 0);
    free(nothing);
  }
  box_is(t, 1, 7, 2, (double[]){15, 0, 40, 20, 5, 20, 10, 20}, "a selection over two lines");
  box_is(t, 6, 9, 1, (double[]){5, 20, 20, 20}, "a line with its newline");
  box_is(t, 6, 6, 1, (double[]){5, 20, 0, 20}, "a caret where the line begins");
  box_is(t, 8, 8, 1, (double[]){25, 20, 0, 20}, "a caret behind the last letter");
  box_is(t, 9, 9, 1, (double[]){5, 40, 0, 20}, "a caret on an empty line");
  check(heard_letter_at(t, 1, 36, 5) == 3 && heard_letter_at(t, 1, 14, 25) == 6, "the letter at a place", 0);
  check(heard_letter_at(t, 1, 900, 45) == 9 && heard_letter_at(t, 1, 900, 900) == 11, "the nearest one", 0);
  // What may be put in there: "ab" 0 to 2, the emoji 3 to 5, the end 12.
  check(!heard_may_replace(t, 1, 0, 2), "nothing in a field that can't be set", 0);
  for (int round = 0; round < 3; round++) {
    size_t at = b.length;
    one(&b, 1, HEARD_ROLE_textbox, round == 1 ? 1u << HEARD_READ_ONLY : round == 2 ? 1u << HEARD_DISABLED : 0, NULL, (int64_t[]){2, 3, 4}, 3);
    ((heard_node *)(b.all + at))->can = HEARD_CAN_SET_TEXT;
    send(t, &b, 1, "", "it can be set");
    check(heard_may(t, 1, HEARD_REPLACE, 0) == !round, "to offer it", 0);
    check(heard_may_replace(t, 1, 0, 2) == !round, "not in one that is read-only or disabled", 0);
  }
  size_t at = b.length;
  one(&b, 1, HEARD_ROLE_textbox, 0, NULL, (int64_t[]){2, 3, 4}, 3);
  ((heard_node *)(b.all + at))->can = HEARD_CAN_SET_TEXT;
  send(t, &b, 1, "", "again");
  check(heard_may_replace(t, 1, 0, 12) && heard_may_replace(t, 1, 12, 12) && heard_may_replace(t, 1, 3, 5), "all, the end, the emoji", 0);
  check(heard_may_replace(t, 1, 8, 10), "over a paragraph's end", 0);
  check(!heard_may_replace(t, 1, 2, 1), "not the wrong way round", 0);
  check(!heard_may_replace(t, 1, 11, 13) && !heard_may_replace(t, 1, -1, 2), "not past the end, nor before the text", 0);
  check(!heard_may_replace(t, 1, 4, 7) && !heard_may_replace(t, 1, 2, 4), "not in the middle of a letter", 0);
  check(!heard_may_replace(t, 99, 0, 0), "not in what isn't there", 0);
  heard_tree *bare = heard_open();
  one(&b, 1, HEARD_ROLE_searchbox, 0, NULL, NULL, 0);
  ((heard_node *)(b.all + sizeof(heard_update)))->can = HEARD_CAN_SET_TEXT;
  send(bare, &b, 1, "", "a field without a text");
  check(heard_may_replace(bare, 1, 0, 0) && !heard_may_replace(bare, 1, -1, 0) && !heard_may_replace(bare, 1, 0, 1), "only at its beginning", 0);
  heard_close(bare, NULL, NULL);
  heard_close(t, NULL, NULL);
}
// Whom a changed text names: a button without a label, though the update hasn't it; not one with a label.
static uint32_t of[10];
static void changed(void *context, int64_t id, uint32_t changes, void **skin) {
  (void)context, (void)skin;
  check(!of[id], "each is told once", 0);
  of[id] = changes;
}
static void renames(void) {
  heard_tree *t = heard_open();
  for (int round = 0; round < 2; round++) {
    static bytes b;
    memset(&b, 0, sizeof b);
    heard_update u = {.version = HEARD_VERSION, .nodes = round ? 3 : 5, .root = 1};
    put(&b, &u, sizeof u);
    if (!round) {
      one(&b, 1, HEARD_ROLE_group, 0, NULL, (int64_t[]){2, 4}, 2);
      one(&b, 2, HEARD_ROLE_button, 0, NULL, (int64_t[]){3}, 1);
      size_t start = b.length;
      heard_node n = {.id = 4, .role = HEARD_ROLE_button, .parts = HEARD_LABEL | HEARD_CHILDREN};
      put(&b, &n, sizeof n);
      put_text(&b, "Close");
      put(&b, (uint32_t[]){1, 0}, 8);
      put(&b, (int64_t[]){5}, 8);
      n.size = (uint32_t)(b.length - start);
      memcpy(b.all + start, &n, sizeof n);
    }
    if (round) one(&b, 2, HEARD_ROLE_button, 0, NULL, (int64_t[]){3}, 1); // as it was
    one(&b, 3, HEARD_ROLE_text, 0, round ? "Pause" : "Play", NULL, 0);
    one(&b, 5, HEARD_ROLE_text, 0, round ? "y" : "x", NULL, 0);
    memset(of, 0, sizeof of);
    check(heard_take(t, b.all, b.length, changed, NULL, NULL), "two buttons are taken", 0);
  }
  // And a field whose second paragraph changed, or goes; last its label alone.
  static bytes f;
  for (int round = 0; round < 4; round++) {
    begin(&f);
    one(&f, 7, HEARD_ROLE_paragraph, 0, round ? "yours" : "mine", NULL, 0);
    if (!round) one(&f, 8, HEARD_ROLE_paragraph, 0, "", NULL, 0);
    if (round == 3) {
      size_t start = f.length;
      heard_node n = {.id = 6, .role = HEARD_ROLE_textbox, .parts = HEARD_LABEL | HEARD_CHILDREN};
      put(&f, &n, sizeof n);
      put_text(&f, "Note");
      put(&f, (uint32_t[]){1, 0}, 8), put(&f, (int64_t[]){7}, 8);
      n.size = (uint32_t)(f.length - start);
      memcpy(f.all + start, &n, sizeof n);
    } else if (round != 1) one(&f, 6, HEARD_ROLE_textbox, 0, NULL, (int64_t[]){7, 8}, round ? 1 : 2);
    if (!round) one(&f, 1, HEARD_ROLE_group, 0, NULL, (int64_t[]){2, 4, 6}, 3);
    finish(&f, round ? 1 + (round >= 2) : 4, 1, 0);
    uint32_t had[10];
    memcpy(had, of, sizeof of);
    memset(of, 0, sizeof of);
    check(heard_take(t, f.all, f.length, changed, NULL, NULL), "a field is taken", 0);
    if (round == 0) check(of[6] == HEARD_IS_NEW, "a new field", 0);
    if (round == 1) check(of[7] == HEARD_NEW_VALUE && of[6] == HEARD_NEW_VALUE, "what is typed is the field's value", 0);
    if (round == 2) check(of[6] == (HEARD_NEW_VALUE | HEARD_NEW_CHILDREN) && !of[7], "so is a paragraph less", 0);
    if (round == 3) check(of[6] == HEARD_NEW_NAME, "a label is no value", 0);
    memcpy(of, had, sizeof of);
  }
  check(of[2] == HEARD_NEW_NAME && of[3] == HEARD_NEW_VALUE, "a button's text is its name", 0);
  check(of[4] == 0 && of[5] == HEARD_NEW_VALUE, "one with a label keeps its name", 0);
  char *name = heard_name(t, 2);
  check(!strcmp(name, "Pause"), "the new name", 0);
  free(name);
  heard_close(t, NULL, NULL);
}
// A switch in a tab, both called what the text in them says: that it is on is no new name. A text of its own is one.
static void switches(void) {
  heard_tree *t = heard_open();
  static bytes b;
  for (int round = 0; round < 3; round++) {
    begin(&b);
    if (!round) one(&b, 3, HEARD_ROLE_text, 0, "Dark", NULL, 0);
    one(&b, 2, HEARD_ROLE_switch, (round ? 2u : 1u) << HEARD_CHECKED, round == 2 ? "er" : NULL, (int64_t[]){3}, 1);
    if (!round) one(&b, 1, HEARD_ROLE_tab, 0, NULL, (int64_t[]){2}, 1);
    finish(&b, round ? 1 : 3, 1, 0);
    memset(of, 0, sizeof of);
    check(heard_take(t, b.all, b.length, changed, NULL, NULL), "a switch is taken", 0);
    if (round == 1) check(of[2] == HEARD_NEW_VALUE && !of[1], "a switch keeps its name", 0);
    if (round == 2) check(of[2] == HEARD_NEW_NAME, "its own text is its name", 0);
  }
  heard_close(t, NULL, NULL);
}
// A row is called by its cells: when one changes, it has a new name too, and so once. Not when a label hides the change.
static void rows(void) {
  heard_tree *t = heard_open();
  static bytes b;
  begin(&b);
  one(&b, 7, HEARD_ROLE_text, 0, "Ann", NULL, 0);
  one(&b, 8, HEARD_ROLE_text, 0, "40", NULL, 0);
  one(&b, 3, HEARD_ROLE_cell, 0, NULL, (int64_t[]){7}, 1);
  one(&b, 4, HEARD_ROLE_cell, 0, NULL, (int64_t[]){8}, 1);
  one(&b, 2, HEARD_ROLE_row, 0, NULL, (int64_t[]){3, 4}, 2);
  one(&b, 1, HEARD_ROLE_table, 0, NULL, (int64_t[]){2}, 1);
  finish(&b, 6, 1, 0);
  memset(of, 0, sizeof of);
  check(heard_take(t, b.all, b.length, changed, NULL, NULL), "a table is taken", 0);
  begin(&b);
  one(&b, 7, HEARD_ROLE_text, 0, "Bo", NULL, 0);
  one(&b, 8, HEARD_ROLE_text, 0, "41", NULL, 0);
  finish(&b, 2, 1, 0);
  memset(of, 0, sizeof of);
  check(heard_take(t, b.all, b.length, changed, NULL, NULL), "two cells' texts are taken", 0);
  check(of[3] == HEARD_NEW_NAME && of[4] == HEARD_NEW_NAME && of[2] == HEARD_NEW_NAME, "a cell's text is its row's name too", 0);
  check(!of[1], "a table has no name by that", 0);
  char *name = heard_name(t, 2);
  check(!strcmp(name, "Bo 41"), "the row's new name", 0);
  free(name);
  // The cell gets a label, which is the row's word then; after that its text is nobody's name any more.
  for (int round = 0; round < 2; round++) {
    begin(&b);
    if (!round) {
      heard_node n = {.id = 4, .role = HEARD_ROLE_cell, .parts = HEARD_LABEL | HEARD_CHILDREN};
      size_t start = b.length;
      put(&b, &n, sizeof n);
      put_text(&b, "forty");
      put(&b, (uint32_t[]){1, 0}, 8), put(&b, (int64_t[]){8}, 8);
      n.size = (uint32_t)(b.length - start);
      memcpy(b.all + start, &n, sizeof n);
    } else one(&b, 8, HEARD_ROLE_text, 0, "42", NULL, 0);
    finish(&b, 1, 1, 0);
    memset(of, 0, sizeof of);
    check(heard_take(t, b.all, b.length, changed, NULL, NULL), "a cell with a label is taken", 0);
    check(round ? !of[2] && !of[4] : of[2] == HEARD_NEW_NAME, "a cell's label is its row's word", 0);
  }
  heard_close(t, NULL, NULL);
}
// A button with a text and a password in it: its dots are no part of the name.
static void secrets(void) {
  heard_tree *t = heard_open();
  static bytes b;
  begin(&b);
  one(&b, 5, HEARD_ROLE_paragraph, 0, "\u2022\u2022", NULL, 0);
  one(&b, 4, HEARD_ROLE_textbox, 1u << HEARD_SECRET, NULL, (int64_t[]){5}, 1);
  one(&b, 3, HEARD_ROLE_text, 0, "Send", NULL, 0);
  one(&b, 1, HEARD_ROLE_button, 0, NULL, (int64_t[]){3, 4}, 2);
  finish(&b, 4, 1, 0);
  check(heard_take(t, b.all, b.length, changed, NULL, NULL), "a button with a password is taken", 0);
  char *name = heard_name(t, 1);
  check(!strcmp(name, "Send"), "a password is no part of a name", 0);
  free(name);
  heard_close(t, NULL, NULL);
}
// A menu item with keys, which are the last part: they are written as each system wants them, and back, and are no new name
// when they change.
static void shortcuts(void) {
  static const heard_key_word words[] = {{"Control", "Ctrl"}, {"ArrowLeft", "Left"}, {"Meta", "Command"}, {NULL, NULL}};
  static const char *const both[][2] = {
      {"Control+C", "Ctrl+C"}, {"Alt+ArrowLeft Meta+Shift+K", "Alt+Left Command+Shift+K"}, {"F1", "F1"}, {"Control+,", "Ctrl+,"}};
  for (int i = 0; i < 4; i++) {
    char *there = heard_keys(both[i][0], words, 0), *back = heard_keys(both[i][1], words, 1);
    check(!strcmp(there, both[i][1]) && !strcmp(back, both[i][0]), "keys written another way", 0);
    free(there), free(back);
  }
  char *part = heard_keys("Controls+Met", words, 0);
  check(!strcmp(part, "Controls+Met") && !heard_keys(NULL, words, 0), "what is no name stays, and nothing", 0);
  free(part);
  heard_tree *t = heard_open();
  static bytes b;
  for (int round = 0; round < 3; round++) {
    begin(&b);
    size_t start = b.length;
    heard_node n = {.id = 1, .role = HEARD_ROLE_menuitem, .parts = HEARD_LABEL};
    put(&b, &n, sizeof n);
    put_text(&b, "Copy");
    if (round) n.parts |= HEARD_KEYS, put_text(&b, round == 1 ? "Control+C" : "Control+D");
    n.size = (uint32_t)(b.length - start);
    memcpy(b.all + start, &n, sizeof n);
    finish(&b, 1, 1, 0);
    memset(of, 0, sizeof of);
    check(heard_take(t, b.all, b.length, changed, NULL, NULL), "an item with keys is taken", 0);
    if (round) check(of[1] == HEARD_NEW_STATE, "other keys", 0);
    char *line = heard_lines(t);
    static const char *const lines[] = {"menuitem \"Copy\"", "menuitem \"Copy\" keys \"Control+C\"", "menuitem \"Copy\" keys \"Control+D\""};
    check(!strcmp(line, lines[round]), "its keys are said, and not as its name", 0);
    free(line);
  }
  heard_close(t, NULL, NULL);
}
// A combobox that shows the text in it; from round 2 on what its value is said as, whatever that text is.
static void shows(void) {
  heard_tree *t = heard_open();
  static bytes b;
  for (int round = 0; round < 4; round++) {
    begin(&b);
    one(&b, 3, HEARD_ROLE_text, 0, round == 0 ? "Plum" : round == 3 ? "Fig" : "Pear", NULL, 0);
    if (round == 0) one(&b, 2, HEARD_ROLE_combobox, 0, NULL, (int64_t[]){3}, 1);
    if (round == 0) one(&b, 1, HEARD_ROLE_group, 0, NULL, (int64_t[]){2}, 1);
    if (round == 2) {
      size_t start = b.length;
      heard_node n = {.id = 2, .role = HEARD_ROLE_combobox, .parts = HEARD_VALUE_TEXT | HEARD_CHILDREN};
      put(&b, &n, sizeof n);
      put_text(&b, "a pear");
      put(&b, (uint32_t[]){1, 0}, 8), put(&b, (int64_t[]){3}, 8);
      n.size = (uint32_t)(b.length - start);
      memcpy(b.all + start, &n, sizeof n);
    }
    finish(&b, round == 0 ? 3 : round == 2 ? 2 : 1, 1, 0);
    memset(of, 0, sizeof of);
    check(heard_take(t, b.all, b.length, changed, NULL, NULL), "a combobox is taken", 0);
    const char *now = heard_shows(t, 2);
    check(now && !strcmp(now, round == 0 ? "Plum" : round == 1 ? "Pear" : "a pear"), "what a combobox shows", 0);
    if (round == 1) check(of[2] == HEARD_NEW_VALUE && of[3] == HEARD_NEW_VALUE, "its text is its value", 0);
    if (round == 3) check(!of[2] && of[3] == HEARD_NEW_VALUE, "not when the value has words of its own", 0);
  }
  check(!heard_shows(t, 3) && !heard_shows(t, 1) && !heard_shows(t, 9), "nothing else shows anything", 0);
  heard_close(t, NULL, NULL);
}
// One of a table by hand: how many are in it and which it is; -1: it doesn't say.
static void counted(bytes *b, int64_t id, uint32_t role, int32_t count, int32_t index, const int64_t *in, uint32_t many) {
  size_t start = b->length;
  heard_node n = {.id = id, .role = role};
  put(b, &n, sizeof n);
  if (count >= 0) n.parts |= HEARD_COUNT, put(b, (int32_t[]){count, 0}, 8);
  if (index >= 0) n.parts |= HEARD_INDEX, put(b, (int32_t[]){index, 0}, 8);
  if (many) n.parts |= HEARD_CHILDREN, put(b, (uint32_t[]){many, 0}, 8), put(b, in, 8 * many);
  n.size = (uint32_t)(b->length - start);
  memcpy(b->all + start, &n, sizeof n);
}
// A table with a group of rows, rows and cells that don't say which they are, and another table within.
static void tables(void) {
  heard_tree *t = heard_open();
  static bytes b;
  for (int round = 0; round < 2; round++) {
    begin(&b);
    counted(&b, 1, HEARD_ROLE_table, round ? -1 : 20, -1, (int64_t[]){2, 6, 12}, 3);
    counted(&b, 2, HEARD_ROLE_rowgroup, -1, -1, (int64_t[]){3, 9}, 2);
    counted(&b, 3, HEARD_ROLE_row, -1, -1, (int64_t[]){4, 5}, 2);
    counted(&b, 4, HEARD_ROLE_columnheader, -1, -1, NULL, 0);
    counted(&b, 5, HEARD_ROLE_columnheader, -1, -1, NULL, 0);
    counted(&b, 6, HEARD_ROLE_row, round ? -1 : 6, 7, (int64_t[]){7, 8}, 2);
    counted(&b, 7, HEARD_ROLE_cell, -1, 2, NULL, 0);
    counted(&b, 8, HEARD_ROLE_cell, -1, -1, NULL, 0);
    counted(&b, 9, HEARD_ROLE_grid, 90, -1, (int64_t[]){10}, 1);
    counted(&b, 10, HEARD_ROLE_row, 90, 80, (int64_t[]){11}, 1);
    counted(&b, 11, HEARD_ROLE_gridcell, -1, 80, NULL, 0);
    counted(&b, 12, HEARD_ROLE_row, -1, -1, (int64_t[]){13}, 1);
    counted(&b, 13, HEARD_ROLE_rowheader, -1, -1, NULL, 0);
    finish(&b, 13, 1, 0);
    check(heard_take(t, b.all, b.length, NULL, NULL, NULL), "a table is taken", 0);
    table_grid g = table_read(t, 1);
    check(g.rows == (round ? 9 : 20) && g.columns == (round ? 4 : 6), "how many rows and columns", 0);
    static const int32_t at[][3] = {{4, 0, 0}, {5, 0, 1}, {7, 7, 2}, {8, 7, 3}, {13, 8, 0}};
    check(g.many == 5, "the cells of its own", 0);
    for (int i = 0; i < 5; i++) {
      const table_cell *c = table_find(&g, at[i][0]);
      check(c && c->row == at[i][1] && c->column == at[i][2] && table_at(&g, c->row, c->column) == c, "where a cell is", 0);
    }
    check(!table_find(&g, 11) && !table_at(&g, 1, 0) && table_find(&g, 8)->row_id == 6, "what isn't there", 0);
    free(g.cells);
  }
  heard_close(t, NULL, NULL);
}
// A window with a log, a notice and one that is busy.
static void speaks(void) {
  enum { WINDOW = 1, LOG, STATUS, FIRST, SAVED, SECOND, WARNING, DEEP };
  const uint32_t polite = 1u << HEARD_LIVE, urgent = 2u << HEARD_LIVE;
  heard_tree *t = heard_open();
  static bytes b;
  b.length = sizeof(heard_update);
  one(&b, WINDOW, HEARD_ROLE_window, 0, NULL, (int64_t[]){LOG, STATUS}, 2);
  one(&b, LOG, HEARD_ROLE_log, polite, NULL, (int64_t[]){FIRST}, 1);
  one(&b, FIRST, HEARD_ROLE_text, 0, "first", NULL, 0);
  one(&b, STATUS, HEARD_ROLE_status, polite, NULL, (int64_t[]){SAVED}, 1);
  one(&b, SAVED, HEARD_ROLE_text, 0, "saved", NULL, 0);
  send(t, &b, 5, "", "what was there is not spoken");
  one(&b, LOG, HEARD_ROLE_log, polite, NULL, (int64_t[]){FIRST, SECOND}, 2);
  one(&b, SECOND, HEARD_ROLE_text, 0, "second", NULL, 0);
  send(t, &b, 2, "second;", "of a log only the new");
  one(&b, SAVED, HEARD_ROLE_text, 0, "saved again", NULL, 0);
  send(t, &b, 1, "saved again;", "a notice's new text");
  one(&b, SAVED, HEARD_ROLE_text, 1u << HEARD_DISABLED, "saved again", NULL, 0);
  send(t, &b, 1, "", "the same text is not spoken again");
  one(&b, STATUS, HEARD_ROLE_status, polite | 1u << HEARD_BUSY, NULL, (int64_t[]){SAVED}, 1);
  one(&b, SAVED, HEARD_ROLE_text, 0, "half", NULL, 0);
  send(t, &b, 2, "", "nothing of one that is busy");
  one(&b, WINDOW, HEARD_ROLE_window, 0, NULL, (int64_t[]){LOG, STATUS, WARNING}, 3);
  one(&b, WARNING, HEARD_ROLE_alert, urgent, NULL, (int64_t[]){DEEP}, 1);
  one(&b, DEEP, HEARD_ROLE_text, 0, "fire", NULL, 0);
  send(t, &b, 3, "!fire;", "a warning that appears, once");
  heard_close(t, NULL, NULL);
}

int main(void) {
  for (unsigned seed = 1; seed <= 300; seed++) follow(seed);
  secrets();
  rows();
  check(spoken > 0, "something was spoken", 0);
  heard_tree *t = heard_open();
  heard_update u = {.version = HEARD_VERSION + 1};
  check(!heard_take(t, &u, sizeof u, NULL, NULL, NULL), "another version is refused", 0);
  u.version = HEARD_VERSION;
  check(!heard_take(t, &u, sizeof u - 1, NULL, NULL, NULL), "too few bytes are refused", 0);
  u.nodes = 1;
  check(!heard_take(t, &u, sizeof u, NULL, NULL, NULL), "a node that isn't there is refused", 0);
  u.nodes = 0;
  u.number = 7;
  check(heard_number(t) == 0 && heard_take(t, &u, sizeof u, NULL, NULL, NULL) && heard_number(t) == 7, "the number of the update", 0);
  u.number = 8;
  u.gone = 1;
  check(!heard_take(t, &u, sizeof u, NULL, NULL, NULL), "one that is gone and isn't there is refused", 0);
  check(heard_number(t) == 7, "and its number isn't taken", 0);
  static bytes b;
  b.length = sizeof u;
  one(&b, 1, HEARD_ROLE_button, 0, NULL, NULL, 0);
  heard_node *n = (heard_node *)(b.all + sizeof u);
  n->can = HEARD_CAN_PRESS;
  n->parts = HEARD_ACTIONS;
  uint32_t two[2] = {2, 0};
  put(&b, two, 8);
  put_text(&b, "Up");
  put_text(&b, "Down");
  n->size = (uint32_t)(b.length - sizeof u);
  bytes *again = malloc(sizeof *again);
  *again = b;
  send(t, &b, 1, "", "a button is taken");
  check(heard_may(t, 1, HEARD_CAN_PRESS, 0) && !heard_may(t, 1, HEARD_CAN_FOCUS, 0), "what it can may be asked", 0);
  check(heard_may(t, 1, HEARD_NAMED, 1) && !heard_may(t, 1, HEARD_NAMED, 2), "an action that it has, by its place", 0);
  check(!heard_may(t, 1, HEARD_NAMED, -1) && !heard_may(t, 2, HEARD_CAN_PRESS, 0), "nothing of nobody", 0);
  b = *again;
  free(again);
  n->states = 1u << HEARD_DISABLED;
  n->can = 0xFFF; // each there is but NAMED, for which it has two, and REPLACE, which SET_TEXT brings
  send(t, &b, 1, "", "it is disabled");
  for (int32_t ask = 1; ask <= HEARD_REPLACE; ask <<= 1) check(ask == HEARD_CAN_SHOW || !heard_may(t, 1, ask, 0), "nothing of what is disabled", 0);
  check(heard_may(t, 1, HEARD_CAN_SHOW, 0), "but to show it", 0);
  heard_close(t, NULL, NULL);
  selects();
  renames();
  reads();
  shows();
  switches();
  shortcuts();
  tables();
  speaks();
}
