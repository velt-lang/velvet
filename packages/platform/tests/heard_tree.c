// The tree that a screen reader hears (native/common/heard.c), by itself: random updates give the same tree as one given
// whole, each node's skin is let go of once, what is live is spoken, and bytes that don't fit are refused. It says nothing
// when all is well. tests/heard_tree.test.velt builds it, with the compiler's checks of addresses where it has them.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../native/common/heard_tree.h"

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

typedef struct {
  _Alignas(8) char all[1 << 16];
  size_t length;
} bytes;
static void put(bytes *b, const void *what, size_t length) {
  memcpy(b->all + b->length, what, length);
  b->length += length;
}
static void fill(bytes *b) {
  while (b->length % 8) b->all[b->length++] = 0;
}
static void put_text(bytes *b, const char *text) {
  uint32_t length = (uint32_t)strlen(text);
  put(b, &length, 4);
  put(b, text, length + 1);
  fill(b);
}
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
  (void)context, (void)id;
  if (!skin) return;
  if (changes & HEARD_IS_NEW) *skin = malloc(1), skins++;
  if (changes & HEARD_IS_GONE) free(*skin), skins--;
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
    check(heard_take(t, b->all, b->length, told, speak, NULL), "an update is taken", seed);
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
  heard_close(t, told, NULL);
  check(skins == 0, "every skin is let go of", seed);
}

// One node by hand, with a text or with others in it.
static void one(bytes *b, int64_t id, uint32_t role, uint32_t states, const char *text, const int64_t *in, uint32_t many) {
  size_t start = b->length;
  heard_node n = {.id = id, .role = role, .states = states};
  uint32_t count[2] = {many, 0};
  put(b, &n, sizeof n);
  if (many) n.parts |= HEARD_CHILDREN, put(b, count, 8), put(b, in, 8 * many);
  if (text) n.parts |= HEARD_TEXT, put_text(b, text);
  n.size = (uint32_t)(b->length - start);
  memcpy(b->all + start, &n, sizeof n);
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
  check(spoken > 0, "something was spoken", 0);
  heard_tree *t = heard_open();
  heard_update u = {.version = HEARD_VERSION + 1};
  check(!heard_take(t, &u, sizeof u, NULL, NULL, NULL), "another version is refused", 0);
  u.version = HEARD_VERSION;
  check(!heard_take(t, &u, sizeof u - 1, NULL, NULL, NULL), "too few bytes are refused", 0);
  u.nodes = 1;
  check(!heard_take(t, &u, sizeof u, NULL, NULL, NULL), "a node that isn't there is refused", 0);
  u.nodes = 0;
  u.gone = 1;
  check(!heard_take(t, &u, sizeof u, NULL, NULL, NULL), "one that is gone and isn't there is refused", 0);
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
  send(t, &b, 1, "", "a button is taken");
  check(heard_may(t, 1, HEARD_CAN_PRESS, 0) && !heard_may(t, 1, HEARD_CAN_FOCUS, 0), "what it can may be asked", 0);
  check(heard_may(t, 1, HEARD_NAMED, 1) && !heard_may(t, 1, HEARD_NAMED, 2), "an action that it has, by its place", 0);
  check(!heard_may(t, 1, HEARD_NAMED, -1) && !heard_may(t, 2, HEARD_CAN_PRESS, 0), "nothing of nobody", 0);
  heard_close(t, NULL, NULL);
  speaks();
}
