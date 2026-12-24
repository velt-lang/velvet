// What a node is in AT-SPI's words (words.c).
#ifndef VUI_WORDS_H
#define VUI_WORDS_H

#include "../common/heard_tree.h"

// AT-SPI's numbers that more than words.c needs (at-spi2-core, atspi-constants.h).
enum {
  STATE_ACTIVE = 1, STATE_BUSY = 3, STATE_CHECKED = 4, STATE_COLLAPSED = 5, STATE_DEFUNCT = 6, STATE_EDITABLE = 7,
  STATE_ENABLED = 8, STATE_EXPANDABLE = 9, STATE_EXPANDED = 10, STATE_FOCUSABLE = 11, STATE_FOCUSED = 12,
  STATE_HORIZONTAL = 14, STATE_MODAL = 16, STATE_MULTI_LINE = 17, STATE_MULTISELECTABLE = 18, STATE_PRESSED = 20,
  STATE_SELECTABLE = 22, STATE_SELECTED = 23, STATE_SENSITIVE = 24, STATE_SHOWING = 25, STATE_SINGLE_LINE = 26,
  STATE_VERTICAL = 29, STATE_VISIBLE = 30, STATE_INDETERMINATE = 32, STATE_REQUIRED = 33,
  STATE_INVALID_ENTRY = 36, STATE_SELECTABLE_TEXT = 38, STATE_CHECKABLE = 41, STATE_HAS_POPUP = 42,
  STATE_READ_ONLY = 43, STATES = 44
};
enum {
  ROLE_PASSWORD_TEXT = 40, ROLE_PUSH_BUTTON = 43, ROLE_TOGGLE_BUTTON = 62, ROLE_APPLICATION = 75,
  ROLE_PUSH_BUTTON_MENU = 129
};
enum { RELATION_LABELLED_BY = 2, RELATION_CONTROLLER_FOR = 3, RELATION_NODE_CHILD_OF = 7, RELATION_DESCRIBED_BY = 18 };
// One bit for each state: `1ull << STATE_…`.
typedef uint64_t states;

uint32_t words_role(const heard_node *n);
const char *words_role_name(uint32_t role); // AT-SPI's own name of its number, as GetRoleName gives it
// What the node says of itself. What only its window knows isn't in it: FOCUSED, ACTIVE, SHOWING.
states words_states(const heard_node *n);
const char *words_state_name(int state); // as StateChanged has it; NULL: it is never told

// The keys that do the same as it, as GetKeyBinding gives them for the first action: "mnemonic;path;keys", of which we have
// the last, ";;Ctrl+Shift+C". This is what Orca says; the attribute `keyshortcuts` it reads in web pages only. From malloc,
// "" when there are none.
char *words_keys(const heard_node *n);

// What AT-SPI has no word for, by the names that browsers give a page's: readers know many of them. Calls `tell` for each.
void words_attributes(const heard_node *n, void (*tell)(void *context, const char *name, const char *value),
                      void *context);

#endif
