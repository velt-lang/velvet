// What all adapters share of what a screen reader hears (heard_tree.h).
#include "heard_tree.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  int64_t id; // 0: the place is free
  int64_t parent;
  heard_node *node;
  void *skin;
  // In an update: what it did, and the turn it was reached in (a loop in the bytes must not hang us).
  uint32_t changes;
} place;
enum { WAS_TOLD = 1 << 30 };

// Places by a hash of the id, the next one when it is taken; at least half of them are free.
struct heard_tree {
  place *places;
  size_t room, count;
  int64_t root, focus;
  int32_t number;
};

static size_t start_of(const heard_tree *t, int64_t id) {
  return (size_t)(((uint64_t)id * 0x9E3779B97F4A7C15u) >> 20) & (t->room - 1);
}
static place *find(const heard_tree *t, int64_t id) {
  if (!id || !t->room) return NULL;
  for (size_t i = start_of(t, id);; i = (i + 1) & (t->room - 1)) {
    if (t->places[i].id == id) return &t->places[i];
    if (!t->places[i].id) return NULL;
  }
}
static place *add(heard_tree *t, int64_t id) {
  if (2 * (t->count + 1) > t->room) {
    place *old = t->places;
    size_t had = t->room;
    t->room = had ? 2 * had : 64;
    t->places = calloc(t->room, sizeof *t->places);
    if (!t->places) abort();
    for (size_t i = 0; i < had; i++) {
      if (!old[i].id) continue;
      size_t at = start_of(t, old[i].id);
      while (t->places[at].id) at = (at + 1) & (t->room - 1);
      t->places[at] = old[i];
    }
    free(old);
  }
  size_t at = start_of(t, id);
  while (t->places[at].id) at = (at + 1) & (t->room - 1);
  t->places[at].id = id;
  t->count++;
  return &t->places[at];
}
static void take_out(heard_tree *t, place *p) {
  free(p->node);
  size_t hole = (size_t)(p - t->places);
  t->count--;
  // Those after it that would no longer be found move up.
  for (size_t i = (hole + 1) & (t->room - 1); t->places[i].id; i = (i + 1) & (t->room - 1)) {
    size_t from = start_of(t, t->places[i].id);
    if (((i - from) & (t->room - 1)) >= ((i - hole) & (t->room - 1))) {
      t->places[hole] = t->places[i];
      hole = i;
    }
  }
  memset(&t->places[hole], 0, sizeof *t->places);
}

heard_tree *heard_open(void) {
  heard_tree *t = calloc(1, sizeof *t);
  if (!t) abort();
  return t;
}
void heard_close(heard_tree *t, heard_told told, void *context) {
  for (size_t i = 0; i < t->room; i++) {
    place *p = &t->places[i];
    if (!p->id) continue;
    if (told) told(context, p->id, HEARD_IS_GONE, &p->skin);
  }
  // Not before: what one is called may be in another.
  for (size_t i = 0; i < t->room; i++) free(t->places[i].node);
  free(t->places);
  free(t);
}

int64_t heard_root(const heard_tree *t) { return t->root; }
int64_t heard_focus(const heard_tree *t) { return t->focus; }
int32_t heard_number(const heard_tree *t) { return t->number; }
size_t heard_size(const heard_tree *t) { return t->count; }
const heard_node *heard_get(const heard_tree *t, int64_t id) {
  place *p = find(t, id);
  return p ? p->node : NULL;
}
int64_t heard_parent(const heard_tree *t, int64_t id) {
  place *p = find(t, id);
  return p ? p->parent : 0;
}
void **heard_skin(const heard_tree *t, int64_t id) {
  place *p = find(t, id);
  return p ? &p->skin : NULL;
}

const char *heard_role_name(uint32_t role) {
#define NAME(name) #name,
  static const char *const names[] = {HEARD_ROLES(NAME)};
#undef NAME
  return role < HEARD_ROLE_COUNT ? names[role] : "group";
}
static int named_by_text(uint32_t role) {
#define CASE(name) case HEARD_ROLE_##name:
  switch (role) {
    HEARD_NAMED_BY_TEXT(CASE)
    return 1;
  }
#undef CASE
  return 0;
}

// --- Texts

static void append(heard_words *out, const char *text, size_t length) {
  if (out->length + length + 1 > out->room) {
    out->room = 2 * (out->length + length + 32);
    out->text = realloc(out->text, out->room);
    if (!out->text) abort();
  }
  memcpy(out->text + out->length, text, length);
  out->length += length;
  out->text[out->length] = 0;
}
void heard_write(heard_words *out, const char *text) { append(out, text, strlen(text)); }
static char *given(heard_words *out) {
  heard_write(out, "");
  return out->text;
}
static void joined(heard_words *out, const char *text, uint32_t bytes) {
  if (!bytes) return;
  if (out->length) append(out, " ", 1);
  append(out, text, bytes);
}

enum { DEEP = 200 }; // no tree of ours is as deep: bytes that went wrong end here
static void text_in(const heard_tree *t, const heard_node *n, heard_words *out, int depth) {
  uint32_t many, bytes;
  const int64_t *in = heard_list(n, HEARD_CHILDREN, &many);
  for (uint32_t i = 0; i < many && depth < DEEP && !HEARD_STATE(n, SECRET); i++) { // a password's dots are nobody's name
    const heard_node *c = heard_get(t, in[i]);
    if (!c) continue;
    const char *text = heard_text(c, HEARD_LABEL, &bytes);
    if (!text) text = heard_text(c, HEARD_TEXT, &bytes);
    if (text) joined(out, text, bytes);
    else text_in(t, c, out, depth + 1);
  }
}
static void names(const heard_tree *t, const heard_node *n, uint32_t part, heard_words *out);
static void name_of(const heard_tree *t, const heard_node *n, heard_words *out, int by_others) {
  uint32_t bytes;
  const char *text = heard_text(n, HEARD_LABEL, &bytes);
  if (text) {
    joined(out, text, bytes);
  } else if (n->parts & HEARD_LABELLED_BY) {
    // One that labels another isn't asked what labels it: two could ask each other for ever.
    if (by_others) names(t, n, HEARD_LABELLED_BY, out);
  } else if (n->role == HEARD_ROLE_text && (text = heard_text(n, HEARD_TEXT, &bytes))) {
    joined(out, text, bytes);
  } else if (named_by_text(n->role)) {
    text_in(t, n, out, 0);
  }
}
static void names(const heard_tree *t, const heard_node *n, uint32_t part, heard_words *out) {
  uint32_t many;
  const int64_t *by = heard_list(n, part, &many);
  for (uint32_t i = 0; i < many; i++) {
    const heard_node *b = heard_get(t, by[i]);
    if (!b) continue;
    size_t had = out->length;
    name_of(t, b, out, 0);
    if (out->length == had) text_in(t, b, out, 0);
  }
}
char *heard_name(const heard_tree *t, int64_t id) {
  heard_words out = {0};
  const heard_node *n = heard_get(t, id);
  if (n) name_of(t, n, &out, 1);
  return given(&out);
}
char *heard_description(const heard_tree *t, int64_t id) {
  heard_words out = {0};
  const heard_node *n = heard_get(t, id);
  uint32_t bytes;
  const char *text = n ? heard_text(n, HEARD_DESCRIPTION, &bytes) : NULL;
  if (text) joined(&out, text, bytes);
  if (n) names(t, n, HEARD_DESCRIBED_BY, &out);
  return given(&out);
}
const char *heard_shows(const heard_tree *t, int64_t id) {
  const heard_node *n = heard_get(t, id);
  if (!n || n->role != HEARD_ROLE_combobox) return NULL;
  uint32_t many, bytes;
  const char *text = heard_text(n, HEARD_VALUE_TEXT, &bytes);
  const int64_t *in = heard_list(n, HEARD_CHILDREN, &many);
  for (uint32_t i = 0; i < many && !text; i++) {
    const heard_node *c = heard_get(t, in[i]);
    if (c && c->role == HEARD_ROLE_text) text = heard_text(c, HEARD_TEXT, &bytes);
  }
  return text;
}
char *heard_keys(const char *keys, const heard_key_word *words, int back) {
  heard_words out = {0};
  if (!keys) return NULL;
  while (*keys) {
    const size_t length = strcspn(keys, "+ ");
    const char *other = NULL;
    for (const heard_key_word *w = words; w->web && !other; w++) {
      const char *name = back ? w->here : w->web;
      if (strlen(name) == length && !memcmp(keys, name, length)) other = back ? w->web : w->here;
    }
    if (other) heard_write(&out, other);
    else append(&out, keys, length);
    keys += length;
    if (*keys) append(&out, keys++, 1);
  }
  return given(&out);
}
char *heard_field(const heard_tree *t, int64_t id) {
  heard_words out = {0};
  const heard_node *n = heard_get(t, id);
  uint32_t many, bytes;
  const int64_t *in = n ? heard_list(n, HEARD_CHILDREN, &many) : NULL;
  int some = 0;
  for (uint32_t i = 0; in && i < many; i++) {
    const heard_node *c = heard_get(t, in[i]);
    if (!c || c->role != HEARD_ROLE_paragraph) continue;
    if (some++) append(&out, "\n", 1);
    const char *text = heard_text(c, HEARD_TEXT, &bytes);
    append(&out, text ? text : "", bytes);
  }
  return some ? given(&out) : NULL;
}

// --- Who is there, and where

int64_t *heard_shown(const heard_tree *t, int64_t id, uint32_t *many) {
  const heard_node *n = heard_get(t, id);
  uint32_t all = 0;
  const int64_t *in = n ? heard_list(n, HEARD_CHILDREN, &all) : NULL;
  int64_t *out = malloc((all + 1) * sizeof *out);
  if (!out) abort();
  *many = 0;
  int by_text = n && !(n->parts & (HEARD_LABEL | HEARD_LABELLED_BY)) && named_by_text(n->role);
  for (uint32_t i = 0; i < all; i++) {
    const heard_node *c = heard_get(t, in[i]);
    if (c && c->role != HEARD_ROLE_paragraph && !(by_text && c->role == HEARD_ROLE_text)) out[(*many)++] = in[i];
  }
  return out;
}
static void scroll_of(const heard_node *n, double *x, double *y, int *can) {
  const float *s = (const float *)heard_part(n, HEARD_SCROLL);
  *x = s ? s[0] : 0;
  *y = s ? s[1] : 0;
  *can = s && (s[2] > 0 || s[3] > 0);
}
void heard_box(const heard_tree *t, int64_t id, double box[4]) {
  const place *p = find(t, id);
  box[0] = box[1] = 0;
  box[2] = p ? p->node->width : 0;
  box[3] = p ? p->node->height : 0;
  for (int depth = 0; p && depth < DEEP; depth++) {
    box[0] += p->node->x;
    box[1] += p->node->y;
    p = find(t, p->parent);
    if (p) {
      double x, y;
      int can;
      scroll_of(p->node, &x, &y, &can);
      box[0] -= x;
      box[1] -= y;
    }
  }
}
// `x` and `y` from the corner of the node that `id` is in, as that is scrolled.
static int64_t at(const heard_tree *t, int64_t id, double x, double y, int depth) {
  const heard_node *n = heard_get(t, id);
  if (!n || depth > DEEP) return 0;
  double sx, sy;
  int scrolls;
  scroll_of(n, &sx, &sy, &scrolls);
  int inside = x >= n->x && y >= n->y && x < n->x + n->width && y < n->y + n->height;
  if (scrolls && !inside) return 0; // what is in it is cut off there
  uint32_t many;
  int64_t *in = heard_shown(t, id, &many), found = 0;
  // The last is painted on top. What is in it may stand out of its box.
  for (uint32_t i = many; i > 0 && !found; i--) found = at(t, in[i - 1], x - n->x + sx, y - n->y + sy, depth + 1);
  free(in);
  return found ? found : inside ? id : 0;
}
int64_t heard_at(const heard_tree *t, double x, double y) { return at(t, t->root, x, y, 0); }

int heard_may(const heard_tree *t, int64_t id, int32_t ask, int32_t which) {
  const heard_node *n = heard_get(t, id);
  if (!n || (HEARD_STATE(n, DISABLED) && ask != HEARD_CAN_SHOW)) return 0;
  if (ask == HEARD_REPLACE) return n->can & HEARD_CAN_SET_TEXT && !HEARD_STATE(n, READ_ONLY);
  if (n->can & ask) return 1;
  uint32_t many;
  heard_list(n, HEARD_ACTIONS, &many);
  return ask == HEARD_NAMED && (uint32_t)which < many;
}

// --- An update

static int part_differs(const heard_node *a, const heard_node *b, uint32_t part) {
  if ((a->parts & part) != (b->parts & part)) return 1;
  if (!(a->parts & part)) return 0;
  const char *pa = heard_part(a, part), *pb = heard_part(b, part);
  // Each part ends where the next begins, or the node does.
  uint32_t next = part << 1;
  while (next <= HEARD_LAST && !(a->parts & next)) next <<= 1;
  const char *ea = next <= HEARD_LAST ? heard_part(a, next) : (const char *)a + a->size;
  next = part << 1;
  while (next <= HEARD_LAST && !(b->parts & next)) next <<= 1;
  const char *eb = next <= HEARD_LAST ? heard_part(b, next) : (const char *)b + b->size;
  return ea - pa != eb - pb || memcmp(pa, pb, (size_t)(ea - pa)) != 0;
}
static int any_differs(const heard_node *a, const heard_node *b, uint32_t parts) {
  for (uint32_t part = 1; part <= HEARD_LAST; part <<= 1) {
    if ((parts & part) && part_differs(a, b, part)) return 1;
  }
  return 0;
}
static int is_field(const heard_node *n) {
  return n->role == HEARD_ROLE_textbox || n->role == HEARD_ROLE_searchbox || n->role == HEARD_ROLE_combobox;
}
// Whether its text is its value. Whatever else has a text is called that.
static int is_words(const heard_node *n) {
  return n->role == HEARD_ROLE_text || n->role == HEARD_ROLE_paragraph || is_field(n);
}
static uint32_t changes_of(const heard_node *a, const heard_node *b) {
  uint32_t c = 0;
  const uint32_t name = is_words(b) ? 0 : HEARD_TEXT;
  if (any_differs(a, b, HEARD_LABEL | HEARD_LABELLED_BY | HEARD_DESCRIPTION | HEARD_DESCRIBED_BY | name)) c |= HEARD_NEW_NAME;
  if (any_differs(a, b, HEARD_VALUE | HEARD_VALUE_TEXT | (HEARD_TEXT & ~name)) ||
      HEARD_STATE(a, CHECKED) != HEARD_STATE(b, CHECKED)) c |= HEARD_NEW_VALUE;
  if (HEARD_STATE(a, EXPANDED) != HEARD_STATE(b, EXPANDED)) c |= HEARD_NEW_EXPANDED;
  if (HEARD_STATE(a, SELECTED) != HEARD_STATE(b, SELECTED)) c |= HEARD_NEW_SELECTED;
  if (part_differs(a, b, HEARD_CHILDREN)) c |= HEARD_NEW_CHILDREN;
  if (part_differs(a, b, HEARD_ACTIVE)) c |= HEARD_NEW_ACTIVE;
  if (part_differs(a, b, HEARD_SELECTION)) c |= HEARD_NEW_SELECTION;
  const uint32_t others = ~((1u << HEARD_BUSY) - 1);
  const uint32_t numbers = HEARD_PLACEHOLDER | HEARD_MIN | HEARD_MAX | HEARD_STEP | HEARD_LEVEL | HEARD_COUNT | HEARD_INDEX;
  if ((a->states & others) != (b->states & others) || a->role != b->role || a->can != b->can ||
      any_differs(a, b, numbers | HEARD_ACTIONS | HEARD_KEYS | HEARD_STATES_TEXT)) c |= HEARD_NEW_STATE;
  const uint32_t places = HEARD_SCROLL | HEARD_LETTERS | HEARD_WORDS | HEARD_LINES | HEARD_TOPS | HEARD_PLACES;
  if (a->x != b->x || a->y != b->y || a->width != b->width || a->height != b->height || any_differs(a, b, places)) c |= HEARD_NEW_PLACE;
  return c;
}

// The one that is spoken when `id` changed: it, or the nearest around it. 0: nobody.
static int64_t live_around(const heard_tree *t, int64_t id) {
  for (int depth = 0; id && depth < DEEP; depth++) {
    const heard_node *n = heard_get(t, id);
    if (!n) return 0;
    if (HEARD_STATE(n, LIVE)) return HEARD_STATE(n, BUSY) ? 0 : id;
    id = heard_parent(t, id);
  }
  return 0;
}
static void speak_of(const heard_tree *t, int64_t id, heard_speak speak, void *context) {
  const heard_node *n = heard_get(t, id);
  heard_words out = {0};
  uint32_t bytes;
  const char *text = heard_text(n, HEARD_LABEL, &bytes);
  if (text) joined(&out, text, bytes);
  text = heard_text(n, HEARD_TEXT, &bytes);
  if (text) joined(&out, text, bytes);
  text_in(t, n, &out, 0);
  if (out.length) speak(context, out.text, HEARD_STATE(heard_get(t, live_around(t, id)), LIVE) == 2);
  free(out.text);
}
// What of an update is spoken: all of a notice of which something is new, of a log only the new. What left is not.
static void speak_all(const heard_tree *t, const int64_t *ids, uint32_t many, heard_speak speak, void *context) {
  int64_t *said = calloc(many + 1, sizeof *said);
  uint32_t count = 0;
  if (!said) abort();
  for (uint32_t i = 0; i < many; i++) {
    const place *p = find(t, ids[i]);
    if (!p || !(p->changes & (HEARD_IS_NEW | HEARD_NEW_NAME | HEARD_NEW_VALUE))) continue;
    int64_t live = live_around(t, ids[i]);
    if (!live) continue;
    int64_t what = live;
    if (heard_get(t, live)->role == HEARD_ROLE_log) {
      // A log that appears is no news by itself. Else the outermost new one in it.
      const place *l = find(t, live);
      if ((l->changes & HEARD_IS_NEW) || ids[i] == live) continue;
      what = ids[i];
      for (int64_t up = p->parent; up && up != live; up = heard_parent(t, up)) {
        const place *around = find(t, up);
        if (around && around->changes & HEARD_IS_NEW) what = up;
      }
    }
    uint32_t k = 0;
    while (k < count && said[k] != what) k++;
    if (k < count) continue;
    said[count++] = what;
    speak_of(t, what, speak, context);
  }
  free(said);
}

// Whether what an update says it has lies in its bytes. What is in the nodes is our own writer's word.
static int fits(const heard_update *u, size_t length) {
  if (length < sizeof *u || u->version != HEARD_VERSION) return 0;
  const char *at = (const char *)(u + 1);
  size_t left = length - sizeof *u;
  for (uint32_t i = 0; i < u->nodes; i++) {
    if (left < sizeof(heard_node)) return 0;
    const heard_node *n = (const heard_node *)at;
    if (n->size < sizeof *n || n->size > left || n->size % 8 || !n->id) return 0;
    at += n->size;
    left -= n->size;
  }
  return left == 8 * (size_t)u->gone;
}

// Those that are called what the text in them says have a new name when that changed, and a field a new value. They are added to `ids` when the
// update hasn't them; there is room for all there are. Gives how many there are then.
// The one whose value `p` is, or is a part of: a field's paragraph, the text that a combobox shows. NULL: nobody.
static place *valued(heard_tree *t, place *p) {
  if (is_field(p->node)) return p;
  place *in = p->node->role == HEARD_ROLE_paragraph || p->node->role == HEARD_ROLE_text ? find(t, p->parent) : NULL;
  if (!in || p->node->role == HEARD_ROLE_paragraph) return in;
  return in->node->role == HEARD_ROLE_combobox && !(in->node->parts & HEARD_VALUE_TEXT) ? in : NULL;
}
static uint32_t add_named(heard_tree *t, int64_t *ids, uint32_t many) {
  uint32_t all = many;
  for (uint32_t i = 0; i < many; i++) {
    place *p = find(t, ids[i]);
    // Of values only words are what something is called, not how far a slider is, nor that a switch is on.
    const uint32_t value = p && is_words(p->node) ? HEARD_NEW_VALUE : 0;
    if (!p || !(p->changes & (HEARD_IS_NEW | HEARD_NEW_NAME | HEARD_NEW_CHILDREN | value))) continue;
    int64_t id = ids[i];
    place *field = valued(t, p);
    if (field) {
      if (field->changes & HEARD_IS_NEW || (field->id == id && !(p->changes & HEARD_NEW_CHILDREN))) continue;
      if (!field->changes) ids[all++] = field->id;
      field->changes |= HEARD_NEW_VALUE;
      continue;
    }
    for (int depth = 0; id && depth < DEEP; depth++) {
      place *n = find(t, id);
      // What has a label is called that alone, also in the name of what it is in: a cell in its row.
      if (!n || n->changes & HEARD_IS_NEW || HEARD_STATE(n->node, SECRET) || (n != p && n->node->parts & HEARD_LABEL)) break;
      if (named_by_text(n->node->role) && !(n->node->parts & (HEARD_LABEL | HEARD_LABELLED_BY))) {
        if (!n->changes) ids[all++] = id;
        n->changes |= HEARD_NEW_NAME;
      }
      id = n->parent;
    }
  }
  return all;
}

int heard_take(heard_tree *t, const void *bytes, size_t length, heard_told told, heard_speak speak, void *context) {
  if ((uintptr_t)bytes % 8) {
    void *copy = malloc(length + 1);
    if (!copy) abort();
    int taken = heard_take(t, memcpy(copy, bytes, length), length, told, speak, context);
    free(copy);
    return taken;
  }
  const heard_update *u = bytes;
  if (!fits(u, length)) return 0;
  int first = !t->count;
  t->number = (int32_t)u->number;
  int64_t *ids = malloc((2 * (size_t)u->nodes + t->count + 1) * sizeof *ids);
  if (!ids) abort();
  const char *from = (const char *)(u + 1);
  for (uint32_t i = 0; i < u->nodes; i++, from += ((const heard_node *)from)->size) {
    const heard_node *n = (const heard_node *)from;
    heard_node *copy = malloc(n->size);
    if (!copy) abort();
    memcpy(copy, n, n->size);
    place *p = find(t, n->id);
    if (p) {
      p->changes = changes_of(p->node, copy);
      free(p->node);
    } else {
      p = add(t, n->id);
      p->changes = HEARD_IS_NEW;
    }
    p->node = copy;
    ids[i] = n->id;
  }
  const int64_t *gone = (const int64_t *)from;
  for (uint32_t i = 0; i < u->nodes; i++) {
    uint32_t many;
    const int64_t *in = heard_list(heard_get(t, ids[i]), HEARD_CHILDREN, &many);
    for (uint32_t k = 0; k < many; k++) {
      place *c = find(t, in[k]);
      if (c) c->parent = ids[i];
    }
  }
  t->root = u->root;
  place *root = find(t, t->root);
  if (root) root->parent = 0;
  int64_t had = t->focus;
  t->focus = u->focus;
  // First those that go: nobody is told of a node by one that isn't there.
  for (uint32_t i = 0; i < u->gone; i++) {
    place *p = find(t, gone[i]);
    if (!p) continue;
    if (told) told(context, p->id, HEARD_IS_GONE, &p->skin);
    take_out(t, find(t, gone[i]));
  }
  if (speak && !first) speak_all(t, ids, u->nodes, speak, context);
  uint32_t all = add_named(t, ids, u->nodes);
  for (uint32_t i = 0; i < all; i++) {
    place *p = find(t, ids[i]);
    if (!p || !p->changes || p->changes & WAS_TOLD) continue;
    if (told) told(context, p->id, p->changes, &p->skin);
    p->changes |= WAS_TOLD;
  }
  if (had != t->focus && told) {
    place *p = find(t, t->focus);
    void *none = NULL;
    told(context, t->focus, HEARD_NEW_FOCUS, p ? &p->skin : &none);
  }
  for (uint32_t i = 0; i < all; i++) {
    place *p = find(t, ids[i]);
    if (p) p->changes = 0;
  }
  free(ids);
  return 1;
}

// --- Tests

static void quoted(heard_words *out, const char *text) {
  append(out, "\"", 1);
  for (; *text; text++) {
    if (*text == '\n') append(out, "\\n", 2);
    else {
      if (*text == '"' || *text == '\\') append(out, "\\", 1);
      append(out, text, 1);
    }
  }
  append(out, "\"", 1);
}
static void say(heard_words *out, int yes, const char *word) {
  if (!yes) return;
  heard_write(out, " ");
  heard_write(out, word);
}
static void say_text(heard_words *out, const char *word, const char *text) {
  if (!text || !*text) return;
  say(out, 1, word);
  heard_write(out, " ");
  quoted(out, text);
}
static void say_either(heard_words *out, int state, const char *word) {
  if (state == 1) heard_write(out, " not");
  say(out, state == 1 || state == 2, word);
}
// As JavaScript writes it: the fewest digits that give the same number again.
static void write_number(heard_words *out, double v) {
  char digits[40];
  for (int count = 1; count <= 17; count++) {
    snprintf(digits, sizeof digits, "%.*g", count, v);
    if (strtod(digits, NULL) == v) break;
  }
  if (fabs(v) < 1e15 && v == floor(v)) snprintf(digits, sizeof digits, "%.0f", v);
  heard_write(out, digits);
}
static void say_number(heard_words *out, const char *word, double v) {
  say(out, 1, word);
  heard_write(out, " ");
  write_number(out, v);
}
static void say_limit(heard_words *out, const char *word, int has, double v) {
  if (has) say_number(out, word, v);
  else {
    say(out, 1, word);
    heard_write(out, " any");
  }
}
static void begin(heard_words *out, int indent, const char *role, const char *name) {
  if (out->length) heard_write(out, "\n");
  for (int i = 0; i < indent; i++) heard_write(out, "  ");
  heard_write(out, role);
  if (name && *name) {
    heard_write(out, " ");
    quoted(out, name);
  }
}
void heard_line(heard_words *out, int indent, const heard_said *s) {
  begin(out, indent, s->role, s->name);
  if (s->text) {
    heard_write(out, " text ");
    quoted(out, s->text);
  }
  if (s->has_selection) {
    char words[64];
    if (s->from == s->to) snprintf(words, sizeof words, " caret %ld", s->to);
    else snprintf(words, sizeof words, " selected %ld to %ld", s->from, s->to);
    heard_write(out, words);
  }
  say_text(out, "placeholder", s->placeholder);
  say(out, s->checked == 3, "mixed");
  say_either(out, s->checked, "checked");
  say_either(out, s->expanded, "expanded");
  say_either(out, s->selected, "selected");
  if (s->has_value) say_number(out, "value", s->value);
  say_text(out, "said", s->said);
  if (s->has_min || s->has_max) {
    say_limit(out, "of", s->has_min, s->min);
    say_limit(out, "to", s->has_max, s->max);
  }
  if (s->has_step) say_number(out, "by", s->step);
  if (s->has_level) say_number(out, "level", s->level);
  if (s->has_index) say_number(out, "index", s->index);
  if (s->has_count) say_number(out, "count", s->count);
  if (s->popup) {
    heard_write(out, " opens ");
    heard_write(out, s->popup);
  }
  say_text(out, "keys", s->keys);
  say(out, s->sorted != NULL, s->sorted);
  say(out, s->turned != NULL, s->turned);
  say(out, s->busy, "busy");
  say(out, s->disabled, "disabled");
  say(out, s->invalid, "invalid");
  say(out, s->required, "required");
  say(out, s->read_only, "readOnly");
  say(out, s->modal, "modal");
  say(out, s->multiple, "multiple");
  say(out, s->multiline, "multiline");
  say(out, s->secret, "secret");
  say(out, s->live != NULL, s->live);
  say_text(out, "described", s->description);
  say_text(out, "active", s->active);
  for (int i = 0; i < s->many_actions; i++) {
    heard_write(out, i ? ", " : " actions ");
    quoted(out, s->actions[i]);
  }
  say(out, s->focused, "focused");
}
void heard_box_line(heard_words *out, int indent, const char *role, const char *name, const double box[4]) {
  begin(out, indent, role, name);
  static const char *const words[] = {" at ", ", ", " is ", " x "};
  for (int i = 0; i < 4; i++) {
    heard_write(out, words[i]);
    write_number(out, box[i]);
  }
}

void heard_notice(heard_words *out, const heard_tree *t, const char *word, int64_t id) {
  const heard_node *n = heard_get(t, id);
  char *name = heard_name(t, id);
  if (out->length) heard_write(out, "\n");
  heard_write(out, word);
  heard_write(out, " ");
  heard_write(out, n ? heard_role_name(n->role) : "nobody");
  if (*name) {
    heard_write(out, " ");
    quoted(out, name);
  }
  free(name);
}
void heard_announced(heard_words *out, const char *text, int urgent) {
  if (out->length) heard_write(out, "\n");
  heard_write(out, urgent ? "announce assertive " : "announce polite ");
  quoted(out, text);
}

static int number_of(const heard_node *n, uint32_t part, double *v) {
  const char *at = heard_part(n, part);
  if (at) *v = *(const double *)at;
  return at != NULL;
}
static int whole_of(const heard_node *n, uint32_t part, int *v) {
  const char *at = heard_part(n, part);
  if (at) *v = *(const int32_t *)at;
  return at != NULL;
}
// A place in a field, counted over all its paragraphs; -1: it is in none of them.
static long place_in(const heard_tree *t, const heard_node *n, int64_t paragraph, int32_t at) {
  uint32_t many;
  const int64_t *in = heard_list(n, HEARD_CHILDREN, &many);
  long before = 0;
  for (uint32_t i = 0; i < many; i++) {
    const heard_node *c = heard_get(t, in[i]);
    if (!c || c->role != HEARD_ROLE_paragraph) continue;
    if (in[i] == paragraph) return before + at;
    uint32_t bytes;
    const char *text = heard_text(c, HEARD_TEXT, &bytes);
    before += (long)heard_units(text, bytes) + 1;
  }
  return -1;
}
size_t heard_units(const char *text, size_t bytes) {
  size_t units = 0;
  for (size_t i = 0; i < bytes; i++) {
    unsigned char b = (unsigned char)text[i];
    units += (b & 0xC0) != 0x80; // a letter begins
    units += b >= 0xF0;          // it takes two
  }
  return units;
}
int heard_selected(const heard_tree *t, int64_t id, long *from, long *to) {
  const heard_node *n = heard_get(t, id);
  const heard_selection *s = n ? (const heard_selection *)heard_part(n, HEARD_SELECTION) : NULL;
  if (!s) return 0;
  long anchor = place_in(t, n, s->anchor, s->anchor_at), caret = place_in(t, n, s->caret, s->caret_at);
  if (anchor < 0 || caret < 0) return 0;
  *from = anchor;
  *to = caret;
  return 1;
}
static const char *word_of(uint32_t which, const char *const *words) { return which ? words[which - 1] : NULL; }
const char *heard_popup_word(uint32_t which) {
  static const char *const words[] = {"menu", "listbox", "dialog", "tree", "grid"};
  return which <= 5 ? word_of(which, words) : NULL;
}
static void line_of(const heard_tree *t, int64_t id, int indent, heard_words *out) {
  static const char *const lives[] = {"polite", "assertive", NULL}, *const sorts[] = {"ascending", "descending", NULL},
                           *const turns[] = {"horizontal", "vertical", NULL};
  const heard_node *n = heard_get(t, id);
  uint32_t bytes, many;
  const int64_t *active = (const int64_t *)heard_part(n, HEARD_ACTIVE);
  char *name = heard_name(t, id), *field = heard_field(t, id), *description = heard_description(t, id);
  char *item = active ? heard_name(t, *active) : NULL;
  const char *act = heard_list(n, HEARD_ACTIONS, &many);
  const char **acts = malloc((many + 1) * sizeof *acts);
  if (!acts) abort();
  for (uint32_t i = 0; i < many; i++, act += heard_text_size(act)) acts[i] = act + 4;
  heard_said s = {.role = heard_role_name(n->role), .name = name, .text = field, .description = description, .active = item};
  s.placeholder = heard_text(n, HEARD_PLACEHOLDER, &bytes);
  s.said = heard_text(n, HEARD_VALUE_TEXT, &bytes);
  s.popup = heard_popup_word(HEARD_STATE(n, POPUP));
  s.keys = heard_text(n, HEARD_KEYS, &bytes);
  s.sorted = word_of(HEARD_STATE(n, SORTED), sorts);
  s.turned = word_of(HEARD_STATE(n, TURNED), turns);
  s.live = word_of(HEARD_STATE(n, LIVE), lives);
  s.checked = (int)HEARD_STATE(n, CHECKED);
  s.expanded = (int)HEARD_STATE(n, EXPANDED);
  s.selected = (int)HEARD_STATE(n, SELECTED);
  s.has_value = number_of(n, HEARD_VALUE, &s.value);
  s.has_min = number_of(n, HEARD_MIN, &s.min);
  s.has_max = number_of(n, HEARD_MAX, &s.max);
  s.has_step = number_of(n, HEARD_STEP, &s.step);
  s.has_level = whole_of(n, HEARD_LEVEL, &s.level);
  s.has_index = whole_of(n, HEARD_INDEX, &s.index);
  s.has_count = whole_of(n, HEARD_COUNT, &s.count);
  s.has_selection = heard_selected(t, id, &s.from, &s.to);
  s.busy = (int)HEARD_STATE(n, BUSY);
  s.disabled = (int)HEARD_STATE(n, DISABLED);
  s.invalid = (int)HEARD_STATE(n, INVALID);
  s.required = (int)HEARD_STATE(n, REQUIRED);
  s.read_only = (int)HEARD_STATE(n, READ_ONLY);
  s.modal = (int)HEARD_STATE(n, MODAL);
  s.multiple = (int)HEARD_STATE(n, MULTIPLE);
  s.multiline = (int)HEARD_STATE(n, MULTILINE);
  s.secret = (int)HEARD_STATE(n, SECRET);
  s.focused = id == heard_focus(t);
  s.actions = acts;
  s.many_actions = (int)many;
  heard_line(out, indent, &s);
  free(name);
  free(field);
  free(description);
  free(item);
  free(acts);
}
static void all_of(const heard_tree *t, int64_t id, int indent, int boxes, heard_words *out) {
  if (!heard_get(t, id) || indent > DEEP) return;
  if (boxes) {
    double box[4];
    char *name = heard_name(t, id);
    heard_box(t, id, box);
    heard_box_line(out, indent, heard_role_name(heard_get(t, id)->role), name, box);
    free(name);
  } else {
    line_of(t, id, indent, out);
  }
  uint32_t many;
  int64_t *in = heard_shown(t, id, &many);
  for (uint32_t i = 0; i < many; i++) all_of(t, in[i], indent + 1, boxes, out);
  free(in);
}
char *heard_lines(const heard_tree *t) {
  heard_words out = {0};
  all_of(t, t->root, 0, 0, &out);
  return given(&out);
}
char *heard_boxes(const heard_tree *t) {
  heard_words out = {0};
  all_of(t, t->root, 0, 1, &out);
  return given(&out);
}
