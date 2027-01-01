// What a screen reader hears of a window, as `vui_window_heard` gets it: packages/a11y/src/bytes.velt writes it, and a test
// there compares this file with it. No pointers; all numbers are little-endian; when the first byte is at a multiple of 8,
// then so are all structs and parts, so they are read where they lie.
//
//   const char *at = (const char *)(u + 1);
//   for (uint32_t i = 0; i < u->nodes; i++, at += ((const heard_node *)at)->size) …
//   uint32_t count; const char *label = heard_text(n, HEARD_LABEL, &count);
#ifndef HEARD_H
#define HEARD_H

#include <stddef.h>
#include <stdint.h>

#define HEARD_VERSION 4

// Then `nodes` nodes, whole ones, new or changed; then `gone` ids, int64_t each. `root` and `focus` may be 0: none.
// `number`: which update it is, 1, 2 and so on, after 2147483647 comes 1 again. The program counts, not the adapter.
typedef struct {
  uint32_t version, nodes, gone, number;
  int64_t root, focus;
} heard_update;

// The box is in points, from the corner of the node it is in, before that one scrolled (HEARD_SCROLL).
typedef struct {
  uint32_t size, role;
  int64_t id;
  uint32_t states, parts;
  int32_t can;
  uint32_t zero;
  float x, y, width, height;
} heard_node;

_Static_assert(sizeof(heard_update) == 32 && offsetof(heard_update, root) == 16, "as packages/a11y writes it");
_Static_assert(sizeof(heard_node) == 48 && offsetof(heard_node, id) == 8 && offsetof(heard_node, x) == 32, "the same");

// clang-format off
#define HEARD_ROLES(X) \
  X(alert) X(alertdialog) X(application) X(article) X(button) X(cell) X(checkbox) X(columnheader) X(combobox) X(dialog) \
  X(document) X(form) X(grid) X(gridcell) X(group) X(heading) X(img) X(link) X(list) X(listbox) X(listitem) X(log) X(main) \
  X(menu) X(menubar) X(menuitem) X(menuitemcheckbox) X(menuitemradio) X(meter) X(navigation) X(none) X(option) \
  X(paragraph) X(progressbar) X(radio) X(radiogroup) X(region) X(row) X(rowgroup) X(rowheader) X(scrollbar) X(search) \
  X(searchbox) X(separator) X(slider) X(spinbutton) X(status) X(switch) X(tab) X(table) X(tablist) X(tabpanel) X(text) \
  X(textbox) X(timer) X(toolbar) X(tooltip) X(tree) X(treegrid) X(treeitem) X(window)
#define HEARD_ROLE(name) HEARD_ROLE_##name,
enum { HEARD_ROLES(HEARD_ROLE) HEARD_ROLE_COUNT };
#undef HEARD_ROLE

// Those that without a label are called what the text in them says. Not a combobox: that is what is chosen.
#define HEARD_NAMED_BY_TEXT(X) \
  X(button) X(cell) X(checkbox) X(columnheader) X(gridcell) X(heading) X(link) X(menuitem) X(menuitemcheckbox) \
  X(menuitemradio) X(option) X(radio) X(row) X(rowheader) X(switch) X(tab) X(tooltip) X(treeitem)

// The bits of `parts`, and what each part is. They follow the node in this order.
enum {
  HEARD_SCROLL = 1 << 0,       // float[4]: x, y, the most x, the most y
  HEARD_LABEL = 1 << 1,        // text
  HEARD_DESCRIPTION = 1 << 2,  // text
  HEARD_PLACEHOLDER = 1 << 3,  // text
  HEARD_VALUE_TEXT = 1 << 4,   // text: how the value is said
  HEARD_VALUE = 1 << 5,        // double
  HEARD_MIN = 1 << 6,          // double
  HEARD_MAX = 1 << 7,          // double
  HEARD_STEP = 1 << 8,         // double
  HEARD_LEVEL = 1 << 9,        // int32_t, from 1
  HEARD_COUNT = 1 << 10,       // int32_t: how many are in it, also those without a node; a table's rows, a row's columns
  HEARD_INDEX = 1 << 11,       // int32_t: which of them it is, from 0
  HEARD_ACTIONS = 1 << 12,     // list of texts: what else can be done with it, by name
  HEARD_CHILDREN = 1 << 13,    // list of int64_t
  HEARD_LABELLED_BY = 1 << 14, // list of int64_t
  HEARD_DESCRIBED_BY = 1 << 15, // list of int64_t
  HEARD_ACTIVE = 1 << 16,      // int64_t: the one in question while the focus stays here
  HEARD_SELECTION = 1 << 17,   // heard_selection
  HEARD_TEXT = 1 << 18,        // text: of a `text`, or of a field's `paragraph`
  HEARD_LETTERS = 1 << 19,     // list of int32_t: where each letter begins in it, in UTF-16
  HEARD_WORDS = 1 << 20,       // list of int32_t: where each word does
  HEARD_LINES = 1 << 21,       // list of int32_t: where each line does
  HEARD_TOPS = 1 << 22,        // list of float: each line's top and height, in the node's box
  HEARD_PLACES = 1 << 23,      // list of float: each letter's left edge and width; none far from what is seen
  // text: the keys that do the same, as the web's aria-keyshortcuts has them: "Control+C", "Alt+Shift+ArrowLeft"; several
  // with a space between. First Control, Alt, Shift and Meta, in that order, then one key: a capital letter, a digit, a sign
  // or its name on the web (Space, Enter, Escape, Backspace, PageUp, F1). They are the keys of this system: Meta is Command
  // on a Mac. How a reader wants them written is the adapter's: `heard_keys`.
  HEARD_KEYS = 1 << 24,
  // text: the program's own words, in the user's language, for those of its states that a system may have no sign of its own for
  // (required, invalid, busy, read only, mixed), as it wants them said; several with ", " between. An adapter whose system has a
  // sign for each takes no notice of it.
  HEARD_STATES_TEXT = 1 << 25,
  HEARD_LAST = HEARD_STATES_TEXT
};

// The bits of `can`: what may be asked of it, with VUI_ASK.
enum {
  HEARD_CAN_PRESS = 1 << 0,
  HEARD_CAN_FOCUS = 1 << 1,
  HEARD_CAN_STEP = 1 << 2,
  HEARD_CAN_SET_NUMBER = 1 << 3,
  HEARD_CAN_SET_TEXT = 1 << 4,
  HEARD_CAN_SELECT = 1 << 5,
  HEARD_CAN_OPEN = 1 << 6,
  HEARD_CAN_CLOSE = 1 << 7,
  HEARD_CAN_SHOW = 1 << 8,
  HEARD_CAN_DISMISS = 1 << 9,
  HEARD_CAN_MENU = 1 << 10,
  HEARD_CAN_SCROLL = 1 << 11
};

// The fields of `states`: the first bit of each, and how many. `HEARD_STATE(n, EXPANDED)` reads one.
enum {
  HEARD_CHECKED = 0, HEARD_CHECKED_BITS = 2,   // 0: not said, 1: no, 2: yes, 3: mixed
  HEARD_EXPANDED = 2, HEARD_EXPANDED_BITS = 2, // 0: not said, 1: no, 2: yes
  HEARD_SELECTED = 4, HEARD_SELECTED_BITS = 2, // the same
  HEARD_BUSY = 6, HEARD_BUSY_BITS = 1,
  HEARD_DISABLED = 7, HEARD_DISABLED_BITS = 1,
  HEARD_INVALID = 8, HEARD_INVALID_BITS = 1,
  HEARD_REQUIRED = 9, HEARD_REQUIRED_BITS = 1,
  HEARD_READ_ONLY = 10, HEARD_READ_ONLY_BITS = 1,
  HEARD_MODAL = 11, HEARD_MODAL_BITS = 1,
  HEARD_MULTIPLE = 12, HEARD_MULTIPLE_BITS = 1,
  HEARD_MULTILINE = 13, HEARD_MULTILINE_BITS = 1,
  HEARD_SECRET = 14, HEARD_SECRET_BITS = 1,
  HEARD_LIVE = 15, HEARD_LIVE_BITS = 2,     // 1: polite, 2: assertive
  HEARD_POPUP = 17, HEARD_POPUP_BITS = 3,   // 1: menu, 2: listbox, 3: dialog, 4: tree, 5: grid
  HEARD_SORTED = 20, HEARD_SORTED_BITS = 2, // 1: ascending, 2: descending
  HEARD_TURNED = 22, HEARD_TURNED_BITS = 2  // 1: horizontal, 2: vertical
};
#define HEARD_STATE(node, name) ((node)->states >> HEARD_##name & ((1u << HEARD_##name##_BITS) - 1))
// clang-format on

// `anchor` and `caret` are the paragraphs, the others the places in them, in UTF-16.
typedef struct {
  int64_t anchor, caret;
  int32_t anchor_at, caret_at;
} heard_selection;

// The ids of those gone come after the last node.
static inline const int64_t *heard_gone(const heard_update *u) {
  const char *at = (const char *)(u + 1);
  for (uint32_t i = 0; i < u->nodes; i++) at += ((const heard_node *)at)->size;
  return (const int64_t *)at;
}
// How long a text is with its length, its zero and what fills it up.
static inline size_t heard_text_size(const char *at) { return (4 + (size_t) * (const uint32_t *)at + 1 + 7) / 8 * 8; }

// Where a part begins, or NULL when the node has none.
static inline const char *heard_part(const heard_node *n, uint32_t part) {
  if (!(n->parts & part)) return NULL;
  const uint32_t texts =
      HEARD_LABEL | HEARD_DESCRIPTION | HEARD_PLACEHOLDER | HEARD_VALUE_TEXT | HEARD_TEXT | HEARD_KEYS | HEARD_STATES_TEXT;
  const uint32_t ids = HEARD_CHILDREN | HEARD_LABELLED_BY | HEARD_DESCRIBED_BY;
  const uint32_t small = HEARD_LETTERS | HEARD_WORDS | HEARD_LINES | HEARD_TOPS | HEARD_PLACES;
  const char *at = (const char *)(n + 1);
  for (uint32_t bit = 1; bit != part; bit <<= 1) {
    if (!(n->parts & bit)) continue;
    size_t many = *(const uint32_t *)at;
    if (bit & texts) at += heard_text_size(at);
    else if (bit & ids) at += 8 + 8 * many;
    else if (bit & small) at += 8 + (4 * many + 7) / 8 * 8;
    else if (bit == HEARD_SCROLL) at += 16;
    else if (bit == HEARD_SELECTION) at += sizeof(heard_selection);
    else if (bit == HEARD_ACTIONS) for (at += 8; many; many--) at += heard_text_size(at);
    else at += 8; // one number
  }
  return at;
}
// UTF-8 with a zero after it; `bytes` without that. NULL when there is none.
static inline const char *heard_text(const heard_node *n, uint32_t part, uint32_t *bytes) {
  const char *at = heard_part(n, part);
  *bytes = at ? *(const uint32_t *)at : 0;
  return at ? at + 4 : NULL;
}
// The items of a list, to be read as what they are. NULL when there is none.
static inline const void *heard_list(const heard_node *n, uint32_t part, uint32_t *many) {
  const char *at = heard_part(n, part);
  *many = at ? *(const uint32_t *)at : 0;
  return at ? at + 8 : NULL;
}

#endif
