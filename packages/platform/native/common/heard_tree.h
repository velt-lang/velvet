// The tree that a screen reader hears, as an adapter keeps it (heard.c): the same for all systems, so that they agree about
// names, places and what is spoken. It has no state but the tree's, and what it gives from malloc is the caller's to free:
// so whoever is asked from several threads needs one lock around it and nothing else.
#ifndef HEARD_TREE_H
#define HEARD_TREE_H

#include "heard.h"

typedef struct heard_tree heard_tree;

// What an update did to a node.
enum {
  HEARD_IS_NEW = 1 << 0,
  HEARD_IS_GONE = 1 << 1,     // it is there for this call yet, and then no more
  HEARD_NEW_NAME = 1 << 2,    // its own label or description; whom that names besides isn't told
  HEARD_NEW_VALUE = 1 << 3,   // also whether it is checked, and a text's text
  HEARD_NEW_EXPANDED = 1 << 4,
  HEARD_NEW_SELECTED = 1 << 5,
  HEARD_NEW_CHILDREN = 1 << 6,
  HEARD_NEW_ACTIVE = 1 << 7,
  HEARD_NEW_SELECTION = 1 << 8, // of text
  HEARD_NEW_STATE = 1 << 9,     // any other of its states
  HEARD_NEW_FOCUS = 1 << 10,    // it has the focus now; with the id 0: nobody has
  HEARD_NEW_PLACE = 1 << 11
};
// `skin`: what the adapter keeps with the node, NULL at first. With HEARD_IS_GONE it lets go of it.
typedef void (*heard_told)(void *context, int64_t id, uint32_t changes, void **skin);
// Something with `live` appeared or changed. `text` lives for the call.
typedef void (*heard_speak)(void *context, const char *text, int urgent);

heard_tree *heard_open(void);
// Tells of each node as gone, first.
void heard_close(heard_tree *t, heard_told told, void *context);
// Takes an update (heard.h). `told` comes for each node that changed, when all of the tree is as it is now. `speak` may be
// NULL. What a first tree has is not spoken: it was there. Gives 0, and does nothing, for bytes of another version
// and for too few or too many.
int heard_take(heard_tree *t, const void *bytes, size_t length, heard_told told, heard_speak speak, void *context);

int64_t heard_root(const heard_tree *t);
int64_t heard_focus(const heard_tree *t);
size_t heard_size(const heard_tree *t);
// NULL: there is no such node. Good until the next update.
const heard_node *heard_get(const heard_tree *t, int64_t id);
int64_t heard_parent(const heard_tree *t, int64_t id); // 0: none
void **heard_skin(const heard_tree *t, int64_t id);

// Those in it that a reader comes to: not a field's paragraphs, nor the text that is only a button's name. From malloc.
int64_t *heard_shown(const heard_tree *t, int64_t id, uint32_t *many);
// What it is called, never NULL, from malloc: its label, what labels it, or the text in it.
char *heard_name(const heard_tree *t, int64_t id);
// Its description and what describes it. As above.
char *heard_description(const heard_tree *t, int64_t id);
// A field's text, its paragraphs with a \n between each two. As above; NULL when it has none.
char *heard_field(const heard_tree *t, int64_t id);
// The selection of a field, counted over that text in UTF-16, the caret at `to`. 0: it has none.
int heard_selected(const heard_tree *t, int64_t id, long *from, long *to);
// How many UTF-16 units a piece of UTF-8 has.
size_t heard_units(const char *text, size_t bytes);
// Where it is, x, y, width and height in points from the window's corner.
void heard_box(const heard_tree *t, int64_t id, double box[4]);
// The innermost node at x, y that a reader comes to; 0: none.
int64_t heard_at(const heard_tree *t, double x, double y);
// Whether `ask`, a VUI_ASK_… of vui.h, may be asked of it: there is such a node, and it `can`. For NAMED `which` says which
// of its actions. An adapter asks this before each VUI_ASK that it queues.
enum { HEARD_NAMED = 4096 };
int heard_may(const heard_tree *t, int64_t id, int32_t ask, int32_t which);

// The name of a role, as JSX has it.
const char *heard_role_name(uint32_t role);
// The word for `HEARD_STATE(n, POPUP)`; NULL for 0.
const char *heard_popup_word(uint32_t which);

// --- Tests: a node as the system's interface tells it, for the one list of expectations. `heard_line` writes it as
// packages/a11y's `Reader.text()` does.
typedef struct {
  const char *role;
  const char *name, *text, *placeholder, *said, *description, *active; // NULL or "": not said
  const char *popup, *sorted, *turned, *live;                          // the words of JSX, or NULL
  int checked, expanded, selected;                                     // as in `states`
  int has_value, has_min, has_max, has_step, has_level, has_index, has_count, has_selection;
  double value, min, max, step;
  int level, index, count;
  long from, to; // the selection
  int busy, disabled, invalid, required, read_only, modal, multiple, multiline, secret, focused;
  const char *const *actions;
  int many_actions;
} heard_said;
typedef struct {
  char *text; // from malloc
  size_t length, room;
} heard_words;
void heard_write(heard_words *out, const char *text);
void heard_line(heard_words *out, int indent, const heard_said *s);
// A line as `Reader.boxes()` has it.
void heard_box_line(heard_words *out, int indent, const char *role, const char *name, const double box[4]);
// All of the tree as itself, as `Reader.text()` and `Reader.boxes()` have it: what an adapter's own answers should give.
// From malloc.
char *heard_lines(const heard_tree *t);
char *heard_boxes(const heard_tree *t);

#endif
