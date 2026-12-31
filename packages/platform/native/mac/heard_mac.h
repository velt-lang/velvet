// platform (Mac, internal): what the files of the adapter for screen readers share. heard.m: who listens, and what they are told of
// changes; heard_nodes.m: which nodes there are, in the Mac's words; heard_node.m: one of them, as AppKit asks it; heard_test.m.
#import "mac.h"
#include "../common/heard_table.h"
// AppKit asks in two ways, by NSAccessibility's methods and by names of attributes, which it calls outdated and uses itself: what
// only a name exists for (WebKit's, which VoiceOver knows) goes by the second.
#pragma clang diagnostic ignored "-Wdeprecated-declarations"

struct vui_heard {
  heard_tree *tree; // NULL: nobody listens, or the program gave nothing yet
  int listens;      // as the program was told
  // While all of the tree goes: its nodes that somebody has. AppKit may ask any of them, and for more, whenever it is told of one:
  // so all of them answer until it was told of the last.
  NSHashTable *going;
  // Tests: what was announced, and what AppKit was told; a line each. Their last answers, which live until the next.
  heard_words announced, notices;
  char *answers[4];
  // The selection that a reader asked for last, until the tree says one: its next words are for there.
  int64_t chosen_in;
  NSRange chosen;
};

@interface VuiNode : NSAccessibilityElement {
 @public
  vui_window *w; // NULL: the node is gone, or the window
  int64_t node_id;
}
@end

// The program is told whether somebody listens, when that changes.
void vui_tell_heard(vui_window *w, int on);
// Nobody listens any more: the tree goes, and its nodes with it.
void vui_deafen(vui_window *w);
// The window's tree, for a reader that asks: from then on somebody listens. NULL: none, or none yet.
heard_tree *vui_tree_of(vui_window *w);

// The Mac's words for our roles, and what is said beside them.
typedef struct {
  NSString *role, *sub;
} vui_role_word;
extern const vui_role_word vui_role_words[HEARD_ROLE_COUNT];
// What has no method of NSAccessibility's, only a name.
enum { VUI_MANY_NAMES = 15 };
extern NSString *const vui_names[VUI_MANY_NAMES];
// What may be asked of a node, by the Mac's names. SCROLL's come with a direction.
typedef struct {
  NSString *name;
  int32_t ask, which;
} vui_act_word;
enum { VUI_MANY_ACTS = 10 };
extern const vui_act_word vui_acts[VUI_MANY_ACTS];

// The one for `id`, nil when it isn't there. It lives until the node is gone; the root of a whole window is the NSWindow.
id vui_node_of(vui_window *w, int64_t id);
// Those that a reader comes to in it.
NSArray *vui_nodes_in(vui_window *w, int64_t id);
// Those with a role somewhere in `id`, each without what is in it.
void vui_nodes_with(vui_window *w, int64_t id, uint32_t role, NSMutableArray *into);
// From 1. An item of a tree that doesn't say it lies one deeper than the item it is in.
int vui_level_of(const heard_tree *t, int64_t id);
// All the items of a tree in the order in which they are read, those in others too.
void vui_items_in(vui_window *w, int64_t id, NSMutableArray *into);
// The rows of the tree that an item is in.
NSArray *vui_rows_around(vui_window *w, int64_t id);
// The place of a cell, or of a row by its first, in the table around it: -1, -1 when it has none.
table_cell vui_cell_of(vui_window *w, int64_t id);
// A box in the window, on the screen as AppKit counts it.
NSRect vui_on_screen(vui_window *w, const double box[4]);
// The innermost at a point of the screen; nil: none.
id vui_node_at(vui_window *w, NSPoint p);
// Where the reader is: the item in question where the focus itself stays on what is around it, but in a field the field.
int64_t vui_focus_of(heard_tree *t);
// What it says by one of `vui_names`; nil: nothing.
id vui_named(vui_window *w, int64_t id, NSString *name);

static inline int is_field(const heard_node *n) {
  return n->role == HEARD_ROLE_textbox || n->role == HEARD_ROLE_searchbox || (n->role == HEARD_ROLE_combobox && n->can & HEARD_CAN_SET_TEXT);
}
static inline int is_checked(const heard_node *n) {
  switch (n->role) {
    case HEARD_ROLE_checkbox:
    case HEARD_ROLE_switch:
    case HEARD_ROLE_radio:
    case HEARD_ROLE_menuitemcheckbox:
    case HEARD_ROLE_menuitemradio:
      return 1;
  }
  return 0;
}
static inline int is_item(const heard_node *n) { return n->role == HEARD_ROLE_treeitem; }
static inline int is_tree(const heard_node *n) { return n->role == HEARD_ROLE_tree; }
static inline NSNumber *whole_of(const heard_node *n, uint32_t part, int more) {
  const char *at = heard_part(n, part);
  return at ? @(*(const int32_t *)at + more) : nil;
}
