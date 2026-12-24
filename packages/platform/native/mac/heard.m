// What a screen reader hears of a window, for VoiceOver and whoever else asks the Mac's accessibility interface. Each node of
// the tree (native/common/heard.c) that is asked for becomes a `VuiNode`, which answers from the tree alone. AppKit asks in
// two ways, by NSAccessibility's methods and by names of attributes, which it calls outdated and uses itself: what only a
// name exists for (WebKit's, which VoiceOver knows) goes by the second.
#import "mac.h"
#include "../common/heard_table.h"
#pragma clang diagnostic ignored "-Wdeprecated-declarations"

struct vui_heard {
  heard_tree *tree; // NULL: nobody listens, or the program gave nothing yet
  int listens;      // as the program was told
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

// --- Who listens: VoiceOver, Switch Control, or somebody who has asked. Ghosts have the test's own.

static int reader, asked;

static void tell(vui_window *w, int on) {
  if (w->heard->listens == on) return;
  w->heard->listens = on;
  vui_event e = vui_event_of(w, VUI_HEARD);
  e.a = on;
  vui_push(e);
  vui_wake(NULL);
}
static void told(void *context, int64_t id, uint32_t changes, void **skin);
static void deafen(vui_window *w) {
  if (w->heard->tree) heard_close(w->heard->tree, told, w);
  w->heard->tree = NULL;
}
static void look(void) {
  for (NSWindow *n in NSApp.windows) {
    if (![n.delegate isKindOfClass:[VuiWindowDelegate class]]) continue;
    vui_window *w = ((VuiWindowDelegate *)n.delegate)->w;
    if (w->ghost) continue;
    tell(w, reader || asked);
    if (!w->heard->listens) deafen(w);
  }
}
// The view was asked. The first answer is empty: when the program's tree is there, AppKit is told to ask again.
static heard_tree *tree_of(vui_window *w) {
  if (!w) return NULL;
  if (!w->heard->listens && !w->ghost && !asked) {
    asked = 1;
    look();
  }
  return w->heard->tree;
}

@interface VuiReaders : NSObject
@end
@implementation VuiReaders
- (void)observeValueForKeyPath:(NSString *)path ofObject:(id)o change:(NSDictionary *)c context:(void *)context {
  NSWorkspace *all = NSWorkspace.sharedWorkspace;
  int now = all.voiceOverEnabled || all.switchControlEnabled;
  if (now == reader) return;
  reader = now;
  // Whoever else asked will ask again.
  if (!reader) asked = 0;
  look();
}
@end

void vui_heard_begin(void) {
  static VuiReaders *watch;
  NSWorkspace *all = NSWorkspace.sharedWorkspace;
  reader = all.voiceOverEnabled || all.switchControlEnabled;
  asked = 0;
  if (watch) return;
  watch = [[VuiReaders alloc] init];
  [all addObserver:watch forKeyPath:@"voiceOverEnabled" options:0 context:NULL];
  [all addObserver:watch forKeyPath:@"switchControlEnabled" options:0 context:NULL];
}
void vui_heard_opened(vui_window *w) {
  w->heard = calloc(1, sizeof *w->heard);
  if (!w->heard) abort();
  if (!w->ghost && (reader || asked)) tell(w, 1);
}
void vui_heard_closed(vui_window *w) {
  deafen(w);
  free(w->heard->announced.text);
  free(w->heard->notices.text);
  for (int i = 0; i < 4; i++) free(w->heard->answers[i]);
  free(w->heard);
  w->heard = NULL;
}

// --- Nodes

// The Mac's words for our roles, and what is said beside them. As WebKit and Chromium have them, whose pages VoiceOver knows.
static const struct {
  NSString *role, *sub;
} WORDS[HEARD_ROLE_COUNT] = {
    [HEARD_ROLE_alert] = {@"AXGroup", @"AXApplicationAlert"},
    [HEARD_ROLE_alertdialog] = {@"AXGroup", @"AXApplicationAlertDialog"},
    [HEARD_ROLE_application] = {@"AXGroup", @"AXWebApplication"},
    [HEARD_ROLE_article] = {@"AXGroup", @"AXDocumentArticle"},
    [HEARD_ROLE_button] = {@"AXButton", nil},
    [HEARD_ROLE_cell] = {@"AXCell", nil},
    [HEARD_ROLE_checkbox] = {@"AXCheckBox", nil},
    [HEARD_ROLE_columnheader] = {@"AXCell", nil},
    [HEARD_ROLE_combobox] = {@"AXComboBox", nil}, // AXPopUpButton where nothing can be typed
    [HEARD_ROLE_dialog] = {@"AXGroup", @"AXApplicationDialog"},
    [HEARD_ROLE_document] = {@"AXGroup", @"AXDocument"},
    [HEARD_ROLE_form] = {@"AXGroup", @"AXLandmarkForm"},
    [HEARD_ROLE_grid] = {@"AXTable", nil},
    [HEARD_ROLE_gridcell] = {@"AXCell", nil},
    [HEARD_ROLE_group] = {@"AXGroup", @"AXApplicationGroup"},
    [HEARD_ROLE_heading] = {@"AXHeading", nil},
    [HEARD_ROLE_img] = {@"AXImage", nil},
    [HEARD_ROLE_link] = {@"AXLink", nil},
    [HEARD_ROLE_list] = {@"AXList", @"AXContentList"},
    [HEARD_ROLE_listbox] = {@"AXList", nil},
    [HEARD_ROLE_listitem] = {@"AXGroup", nil},
    [HEARD_ROLE_log] = {@"AXGroup", @"AXApplicationLog"},
    [HEARD_ROLE_main] = {@"AXGroup", @"AXLandmarkMain"},
    [HEARD_ROLE_menu] = {@"AXMenu", nil},
    [HEARD_ROLE_menubar] = {@"AXMenuBar", nil},
    [HEARD_ROLE_menuitem] = {@"AXMenuItem", nil},
    [HEARD_ROLE_menuitemcheckbox] = {@"AXMenuItem", nil},
    [HEARD_ROLE_menuitemradio] = {@"AXMenuItem", nil},
    [HEARD_ROLE_meter] = {@"AXLevelIndicator", @"AXMeter"},
    [HEARD_ROLE_navigation] = {@"AXGroup", @"AXLandmarkNavigation"},
    [HEARD_ROLE_none] = {@"AXGroup", nil},
    [HEARD_ROLE_option] = {@"AXStaticText", nil},
    [HEARD_ROLE_paragraph] = {@"AXGroup", nil},
    [HEARD_ROLE_progressbar] = {@"AXProgressIndicator", nil},
    [HEARD_ROLE_radio] = {@"AXRadioButton", nil},
    [HEARD_ROLE_radiogroup] = {@"AXRadioGroup", nil},
    [HEARD_ROLE_region] = {@"AXGroup", @"AXLandmarkRegion"},
    [HEARD_ROLE_row] = {@"AXRow", @"AXTableRow"},
    [HEARD_ROLE_rowgroup] = {@"AXGroup", nil},
    [HEARD_ROLE_rowheader] = {@"AXCell", nil},
    [HEARD_ROLE_scrollbar] = {@"AXScrollBar", nil},
    [HEARD_ROLE_search] = {@"AXGroup", @"AXLandmarkSearch"},
    [HEARD_ROLE_searchbox] = {@"AXTextField", @"AXSearchField"},
    [HEARD_ROLE_separator] = {@"AXSplitter", nil},
    [HEARD_ROLE_slider] = {@"AXSlider", nil},
    [HEARD_ROLE_spinbutton] = {@"AXIncrementor", nil},
    [HEARD_ROLE_status] = {@"AXGroup", @"AXApplicationStatus"},
    [HEARD_ROLE_switch] = {@"AXCheckBox", @"AXSwitch"},
    [HEARD_ROLE_tab] = {@"AXRadioButton", @"AXTabButton"},
    [HEARD_ROLE_table] = {@"AXTable", nil},
    [HEARD_ROLE_tablist] = {@"AXTabGroup", nil},
    [HEARD_ROLE_tabpanel] = {@"AXGroup", @"AXTabPanel"},
    [HEARD_ROLE_text] = {@"AXStaticText", nil},
    [HEARD_ROLE_textbox] = {@"AXTextField", nil}, // AXTextArea of several lines; AXSecureTextField
    [HEARD_ROLE_timer] = {@"AXGroup", @"AXApplicationTimer"},
    [HEARD_ROLE_toolbar] = {@"AXToolbar", nil},
    [HEARD_ROLE_tooltip] = {@"AXGroup", @"AXUserInterfaceTooltip"},
    [HEARD_ROLE_tree] = {@"AXOutline", nil},
    [HEARD_ROLE_treegrid] = {@"AXTable", nil},
    [HEARD_ROLE_treeitem] = {@"AXRow", @"AXOutlineRow"},
    [HEARD_ROLE_window] = {@"AXWindow", @"AXStandardWindow"},
};

static NSString *string_of(char *mine) {
  NSString *s = vui_string(mine ? mine : "");
  free(mine);
  return s;
}
static NSString *part_of(const heard_node *n, uint32_t part) {
  uint32_t bytes;
  const char *text = heard_text(n, part, &bytes);
  return text ? vui_string(text) : nil;
}
static NSNumber *number_of(const heard_node *n, uint32_t part) {
  const char *at = heard_part(n, part);
  return at ? @(*(const double *)at) : nil;
}
static NSNumber *whole_of(const heard_node *n, uint32_t part, int more) {
  const char *at = heard_part(n, part);
  return at ? @(*(const int32_t *)at + more) : nil;
}
static int is_field(const heard_node *n) {
  return n->role == HEARD_ROLE_textbox || n->role == HEARD_ROLE_searchbox || (n->role == HEARD_ROLE_combobox && n->can & HEARD_CAN_SET_TEXT);
}
static int is_checked(const heard_node *n) {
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

// The one for `id`, which is there. It lives until the node is gone; the root of a whole window is the NSWindow.
static id node_of(vui_window *w, int64_t id) {
  heard_tree *t = w->heard->tree;
  const heard_node *n = t ? heard_get(t, id) : NULL;
  if (!n) return nil;
  if (id == heard_root(t) && n->role == HEARD_ROLE_window) return NSAccessibilityUnignoredAncestor(w->view);
  void **skin = heard_skin(t, id);
  if (!*skin) {
    VuiNode *made = [[VuiNode alloc] init];
    made->w = w;
    made->node_id = id;
    *skin = made;
  }
  return (VuiNode *)*skin;
}
static NSArray *children_of(vui_window *w, int64_t id) {
  uint32_t many;
  int64_t *in = heard_shown(w->heard->tree, id, &many);
  NSMutableArray *all = [NSMutableArray arrayWithCapacity:many];
  for (uint32_t i = 0; i < many; i++) [all addObject:node_of(w, in[i])];
  free(in);
  return all;
}
// Those with a role somewhere in `id`, each without what is in it.
static void collect(vui_window *w, int64_t id, uint32_t role, NSMutableArray *into) {
  uint32_t many;
  int64_t *in = heard_shown(w->heard->tree, id, &many);
  for (uint32_t i = 0; i < many; i++) {
    if (heard_get(w->heard->tree, in[i])->role == role) [into addObject:node_of(w, in[i])];
    else collect(w, in[i], role, into);
  }
  free(in);
}
// The nearest around `id` that `is` one; NULL: none.
static const heard_node *around(vui_window *w, int64_t id, int (*is)(const heard_node *)) {
  const heard_node *n = NULL;
  while ((id = heard_parent(w->heard->tree, id)) && (n = heard_get(w->heard->tree, id))) {
    if (is(n)) return n;
  }
  return NULL;
}
// What it offers. Of what is disabled only to be shown, as `heard_may` has it: what is refused isn't offered either.
static int32_t offers(const heard_node *n) { return HEARD_STATE(n, DISABLED) ? n->can & VUI_ASK_SHOW : n->can; }
static int is_item(const heard_node *n) { return n->role == HEARD_ROLE_treeitem; }
static int is_tree(const heard_node *n) { return n->role == HEARD_ROLE_tree; }
// From 1. An item of a tree that doesn't say it lies one deeper than the item it is in.
static int level_of(const heard_tree *t, int64_t id) {
  int around = 1;
  for (const heard_node *n; (n = heard_get(t, id)); id = heard_parent(t, id)) {
    const char *says = heard_part(n, HEARD_LEVEL);
    if (is_tree(n)) break;
    if (!is_item(n) && n->role != HEARD_ROLE_row) continue;
    if (says) return *(const int32_t *)says + around - 1;
    around++;
  }
  return around > 1 ? around - 1 : 1;
}
// All the items of a tree in the order in which they are read, those in others too.
static void collect_items(vui_window *w, int64_t id, NSMutableArray *into) {
  uint32_t many;
  int64_t *in = heard_shown(w->heard->tree, id, &many);
  for (uint32_t i = 0; i < many; i++) {
    if (is_item(heard_get(w->heard->tree, in[i]))) [into addObject:node_of(w, in[i])];
    collect_items(w, in[i], into);
  }
  free(in);
}
// The rows of the tree that an item is in.
static NSArray *rows_around(vui_window *w, int64_t id) {
  NSMutableArray *all = [NSMutableArray array];
  while ((id = heard_parent(w->heard->tree, id)) && !is_tree(heard_get(w->heard->tree, id))) {}
  if (id) collect_items(w, id, all);
  return all;
}
static int is_text(const heard_node *n) { return is_field(n) || n->role == HEARD_ROLE_text; }
static int counts(const heard_node *n) { return (n->parts & HEARD_COUNT) != 0; }
static int is_row(const heard_node *n) { return n->role == HEARD_ROLE_row; }
// The place of a cell, or of a row by its first, in the table around it: -1, -1 when it has none.
static table_cell cell_of(vui_window *w, int64_t id) {
  heard_tree *t = w->heard->tree;
  table_cell at = {.row = -1, .column = -1};
  int64_t in = heard_parent(t, id);
  for (const heard_node *n; (n = heard_get(t, in)) && !table_is(n);) in = heard_parent(t, in);
  if (!heard_get(t, in)) return at;
  table_grid g = table_read(t, in);
  const table_cell *found = table_find(&g, id);
  for (uint32_t i = 0; i < g.many && !found; i++) {
    if (g.cells[i].row_id == id) found = &g.cells[i];
  }
  if (found) at = *found;
  free(g.cells);
  return at;
}
static NSRange range_of(int32_t at) { return at < 0 ? NSMakeRange(NSNotFound, 0) : NSMakeRange((NSUInteger)at, 1); }

static NSRect on_screen(vui_window *w, const double box[4]) {
  return [w->window convertRectToScreen:[w->view convertRect:NSMakeRect(box[0], box[1], box[2], box[3]) toView:nil]];
}
static id hit(vui_window *w, NSPoint p) {
  heard_tree *t = tree_of(w);
  if (!t) return nil;
  p = [w->view convertPoint:[w->window convertPointFromScreen:p] fromView:nil];
  return node_of(w, heard_at(t, p.x, p.y));
}
// Where the reader is: the item in question where the focus itself stays on what is around it, but in a field the field.
static int64_t focus_of(heard_tree *t) {
  int64_t id = heard_focus(t);
  const heard_node *n = heard_get(t, id);
  const char *active = n && !is_field(n) && n->role != HEARD_ROLE_combobox ? heard_part(n, HEARD_ACTIVE) : NULL;
  return active && heard_get(t, *(const int64_t *)active) ? *(const int64_t *)active : id;
}

static BOOL ask(VuiNode *of, int32_t what, vui_event e) {
  heard_tree *t = of->w ? of->w->heard->tree : NULL;
  if (!t || !(what == VUI_ASK_REPLACE ? heard_may_replace(t, of->node_id, (long)e.x, (long)e.y) : heard_may(t, of->node_id, what, e.b))) return NO;
  e.kind = VUI_ASK;
  if (what == VUI_ASK_REPLACE) e.b = heard_number(t);
  e.window = of->w;
  e.a = what;
  e.c = (int32_t)of->node_id;
  e.d = (int32_t)(of->node_id >> 32);
  vui_push(e);
  vui_wake(NULL);
  return YES;
}

// What has no method of NSAccessibility's, only a name.
static NSString *const NAMES[] = {
    @"AXInvalid",          @"AXElementBusy",        @"AXHasPopup",      @"AXPopupValue",     @"AXARIALive",
    @"AXARIAPosInSet",     @"AXARIASetSize",        @"AXARIARowCount",  @"AXARIAColumnCount", @"AXARIARowIndex",
    @"AXARIAColumnIndex",  @"AXMenuItemMarkChar",   @"AXActiveElement", @"AXIsMultiSelectable",
};
enum { MANY_NAMES = sizeof NAMES / sizeof *NAMES };
static id named(vui_window *w, int64_t id, NSString *name) {
  const heard_node *n = heard_get(w->heard->tree, id);
  if ([name isEqual:@"AXInvalid"]) return HEARD_STATE(n, INVALID) ? @"true" : is_field(n) ? @"false" : nil;
  if ([name isEqual:@"AXElementBusy"]) return HEARD_STATE(n, BUSY) ? @YES : nil;
  const char *opens = heard_popup_word(HEARD_STATE(n, POPUP));
  if ([name isEqual:@"AXHasPopup"]) return opens ? @YES : nil;
  if ([name isEqual:@"AXPopupValue"]) return opens ? @(opens) : nil;
  if ([name isEqual:@"AXARIALive"]) {
    uint32_t live = HEARD_STATE(n, LIVE);
    return live == 2 ? @"assertive" : live ? @"polite" : nil;
  }
  if ([name isEqual:@"AXIsMultiSelectable"]) return HEARD_STATE(n, MULTIPLE) ? @YES : nil;
  if ([name isEqual:@"AXMenuItemMarkChar"]) {
    if (!is_checked(n) || !WORDS[n->role].role || ![WORDS[n->role].role isEqual:@"AXMenuItem"]) return nil;
    return HEARD_STATE(n, CHECKED) < 2 ? @"" : n->role == HEARD_ROLE_menuitemradio ? @"•" : @"✓";
  }
  if ([name isEqual:@"AXActiveElement"]) {
    const char *active = heard_part(n, HEARD_ACTIVE);
    return active ? node_of(w, *(const int64_t *)active) : nil;
  }
  // Which of how many. A list's rows that aren't there have no node, so nobody can count them.
  int row = is_row(n), cell = table_is_cell(n);
  if ([name isEqual:@"AXARIARowCount"]) return table_is(n) ? whole_of(n, HEARD_COUNT, 0) : nil;
  if ([name isEqual:@"AXARIARowIndex"] || [name isEqual:@"AXARIAColumnIndex"]) {
    if (!cell && !(row && [name isEqual:@"AXARIARowIndex"])) return nil;
    // (A row may have no cells yet.)
    if (row && n->parts & HEARD_INDEX) return whole_of(n, HEARD_INDEX, 1);
    table_cell at = cell_of(w, id);
    return at.row < 0 ? nil : @(([name isEqual:@"AXARIARowIndex"] ? at.row : at.column) + 1);
  }
  if ([name isEqual:@"AXARIAColumnCount"]) {
    if (!table_is(n)) return nil;
    table_grid g = table_read(w->heard->tree, id);
    free(g.cells);
    return g.columns ? @(g.columns) : nil;
  }
  if (row || cell) return nil;
  if ([name isEqual:@"AXARIAPosInSet"]) return whole_of(n, HEARD_INDEX, 1);
  if ([name isEqual:@"AXARIASetSize"] && n->parts & HEARD_INDEX) {
    // In a tree the count is of its first level only.
    const char *level = heard_part(n, HEARD_LEVEL);
    const heard_node *set = level && *(const int32_t *)level > 1 ? NULL : around(w, id, counts);
    return set ? whole_of(set, HEARD_COUNT, 0) : nil;
  }
  return nil;
}

// What may be asked of it, by the Mac's names. SCROLL's come with a direction.
static const struct {
  NSString *name;
  int32_t ask, which;
} ACTS[] = {
    {@"AXPress", VUI_ASK_PRESS, 0},
    {@"AXIncrement", VUI_ASK_STEP, 1},
    {@"AXDecrement", VUI_ASK_STEP, -1},
    {@"AXShowMenu", VUI_ASK_MENU, 0},
    {@"AXCancel", VUI_ASK_DISMISS, 0},
    {@"AXScrollToVisible", VUI_ASK_SHOW, 0},
    {@"AXScrollUpByPage", VUI_ASK_SCROLL, VUI_EDIT_PAGE_UP},
    {@"AXScrollDownByPage", VUI_ASK_SCROLL, VUI_EDIT_PAGE_DOWN},
    {@"AXScrollLeftByPage", VUI_ASK_SCROLL, VUI_EDIT_LEFT},
    {@"AXScrollRightByPage", VUI_ASK_SCROLL, VUI_EDIT_RIGHT},
};
enum { MANY_ACTS = sizeof ACTS / sizeof *ACTS };

@implementation VuiNode
- (const heard_node *)node { return w && w->heard->tree ? heard_get(w->heard->tree, node_id) : NULL; }
- (BOOL)isAccessibilityElement { return [self node] != NULL; }
- (NSAccessibilityRole)accessibilityRole {
  const heard_node *n = [self node];
  if (!n) return NSAccessibilityUnknownRole;
  if (n->role == HEARD_ROLE_textbox && HEARD_STATE(n, MULTILINE)) return NSAccessibilityTextAreaRole;
  if (n->role == HEARD_ROLE_combobox && !is_field(n)) return NSAccessibilityPopUpButtonRole;
  return WORDS[n->role].role;
}
- (NSAccessibilitySubrole)accessibilitySubrole {
  const heard_node *n = [self node];
  if (!n) return nil;
  if (HEARD_STATE(n, SECRET)) return NSAccessibilitySecureTextFieldSubrole;
  return WORDS[n->role].sub;
}
- (NSString *)accessibilityRoleDescription {
  return NSAccessibilityRoleDescription(self.accessibilityRole, self.accessibilitySubrole);
}
- (id)accessibilityParent {
  if (![self node]) return nil;
  int64_t in = heard_parent(w->heard->tree, node_id);
  return (in ? node_of(w, in) : nil) ?: NSAccessibilityUnignoredAncestor(w->view);
}
- (NSArray *)accessibilityChildren { return [self node] ? children_of(w, node_id) : @[]; }
- (id)accessibilityWindow { return [self node] ? w->window : nil; }
- (id)accessibilityTopLevelUIElement { return [self node] ? w->window : nil; }
- (NSRect)accessibilityFrame {
  if (![self node]) return NSZeroRect;
  double box[4];
  heard_box(w->heard->tree, node_id, box);
  return on_screen(w, box);
}
- (id)accessibilityHitTest:(NSPoint)p { return [self node] ? hit(w, p) : nil; }
- (id)accessibilityFocusedUIElement {
  return [self node] ? node_of(w, focus_of(w->heard->tree)) : nil;
}
- (BOOL)accessibilityNotifiesWhenDestroyed { return YES; }

// Its own text is a control's title; what the program calls it is its label. A text says itself by its value.
- (NSString *)accessibilityTitle {
  const heard_node *n = [self node];
  if (!n || n->role == HEARD_ROLE_text || n->parts & (HEARD_LABEL | HEARD_LABELLED_BY)) return nil;
  NSString *s = string_of(heard_name(w->heard->tree, node_id));
  return s.length ? s : nil;
}
- (NSString *)accessibilityLabel {
  const heard_node *n = [self node];
  if (!n || !(n->parts & (HEARD_LABEL | HEARD_LABELLED_BY))) return nil;
  return string_of(heard_name(w->heard->tree, node_id));
}
- (NSString *)accessibilityHelp {
  if (![self node]) return nil;
  NSString *s = string_of(heard_description(w->heard->tree, node_id));
  return s.length ? s : nil;
}
- (NSString *)accessibilityPlaceholderValue {
  const heard_node *n = [self node];
  return n ? part_of(n, HEARD_PLACEHOLDER) : nil;
}
- (id)accessibilityValue {
  const heard_node *n = [self node];
  if (!n) return nil;
  if (is_checked(n)) return @(HEARD_STATE(n, CHECKED) ? HEARD_STATE(n, CHECKED) - 1 : 0);
  if (n->role == HEARD_ROLE_tab) return @(HEARD_STATE(n, SELECTED) == 2);
  if (n->role == HEARD_ROLE_heading) return whole_of(n, HEARD_LEVEL, 0);
  if (n->role == HEARD_ROLE_text || n->role == HEARD_ROLE_option) return string_of(heard_name(w->heard->tree, node_id));
  if (is_field(n)) return string_of(heard_field(w->heard->tree, node_id));
  const char *shows = heard_shows(w->heard->tree, node_id);
  if (shows) return vui_string(shows);
  return number_of(n, HEARD_VALUE) ?: part_of(n, HEARD_VALUE_TEXT);
}
- (NSString *)accessibilityValueDescription {
  const heard_node *n = [self node];
  return n && n->parts & HEARD_VALUE ? part_of(n, HEARD_VALUE_TEXT) : nil;
}
- (id)accessibilityMinValue {
  const heard_node *n = [self node];
  return n ? number_of(n, HEARD_MIN) : nil;
}
- (id)accessibilityMaxValue {
  const heard_node *n = [self node];
  return n ? number_of(n, HEARD_MAX) : nil;
}
- (NSAccessibilityOrientation)accessibilityOrientation {
  const heard_node *n = [self node];
  uint32_t turned = n ? HEARD_STATE(n, TURNED) : 0;
  return turned == 1   ? NSAccessibilityOrientationHorizontal
         : turned == 2 ? NSAccessibilityOrientationVertical
                       : NSAccessibilityOrientationUnknown;
}
- (NSAccessibilitySortDirection)accessibilitySortDirection {
  const heard_node *n = [self node];
  uint32_t sorted = n ? HEARD_STATE(n, SORTED) : 0;
  return sorted == 1   ? NSAccessibilitySortDirectionAscending
         : sorted == 2 ? NSAccessibilitySortDirectionDescending
                       : NSAccessibilitySortDirectionUnknown;
}
- (BOOL)isAccessibilityEnabled {
  const heard_node *n = [self node];
  return n && !HEARD_STATE(n, DISABLED);
}
- (BOOL)isAccessibilitySelected {
  const heard_node *n = [self node];
  return n && HEARD_STATE(n, SELECTED) == 2;
}
- (BOOL)isAccessibilityExpanded {
  const heard_node *n = [self node];
  return n && HEARD_STATE(n, EXPANDED) == 2;
}
- (BOOL)isAccessibilityDisclosed { return self.accessibilityExpanded; }
- (NSInteger)accessibilityDisclosureLevel {
  return [self node] ? level_of(w->heard->tree, node_id) - 1 : 0;
}
- (NSInteger)accessibilityIndex {
  const heard_node *n = [self node];
  return n ? whole_of(n, HEARD_INDEX, 0).integerValue : 0;
}
- (BOOL)isAccessibilityModal {
  const heard_node *n = [self node];
  return n && HEARD_STATE(n, MODAL);
}
- (BOOL)isAccessibilityRequired {
  const heard_node *n = [self node];
  return n && HEARD_STATE(n, REQUIRED);
}
- (BOOL)isAccessibilityProtectedContent {
  const heard_node *n = [self node];
  return n && HEARD_STATE(n, SECRET);
}
- (BOOL)isAccessibilityFocused { return [self node] && focus_of(w->heard->tree) == node_id; }
- (NSRange)accessibilitySelectedTextRange {
  long from, to;
  if (![self node] || !heard_selected(w->heard->tree, node_id, &from, &to)) return NSMakeRange(NSNotFound, 0);
  return NSMakeRange((NSUInteger)MIN(from, to), (NSUInteger)labs(to - from));
}

// Text, counted in UTF-16 as AppKit does. A reader asks for it by letter, word and line, and draws its frame there.
- (const heard_node *)textNode {
  const heard_node *n = [self node];
  return n && is_text(n) ? n : NULL;
}
- (NSInteger)accessibilityNumberOfCharacters { return [self textNode] ? heard_length(w->heard->tree, node_id) : 0; }
- (NSRange)accessibilityVisibleCharacterRange { return NSMakeRange(0, (NSUInteger)self.accessibilityNumberOfCharacters); }
- (NSString *)accessibilityStringForRange:(NSRange)r {
  if (![self textNode] || r.location == NSNotFound) return nil;
  return string_of(heard_text_in(w->heard->tree, node_id, (heard_range){(long)r.location, (long)NSMaxRange(r)}));
}
- (NSAttributedString *)accessibilityAttributedStringForRange:(NSRange)r {
  NSString *s = [self accessibilityStringForRange:r];
  return s ? [[[NSAttributedString alloc] initWithString:s] autorelease] : nil;
}
- (NSString *)accessibilitySelectedText {
  NSRange r = self.accessibilitySelectedTextRange;
  return r.location == NSNotFound ? nil : [self accessibilityStringForRange:r];
}
- (NSInteger)accessibilityInsertionPointLineNumber {
  long from, to;
  if (![self node] || !heard_selected(w->heard->tree, node_id, &from, &to)) return 0;
  return heard_line_number(w->heard->tree, node_id, to);
}
- (NSInteger)accessibilityLineForIndex:(NSInteger)i {
  return [self textNode] ? heard_line_number(w->heard->tree, node_id, i) : 0;
}
- (NSRange)accessibilityRangeForLine:(NSInteger)line {
  heard_range r;
  if (![self textNode] || !heard_line_range(w->heard->tree, node_id, line, &r)) return NSMakeRange(NSNotFound, 0);
  return NSMakeRange((NSUInteger)r.from, (NSUInteger)(r.to - r.from));
}
- (NSRange)accessibilityRangeForIndex:(NSInteger)i {
  if (![self textNode]) return NSMakeRange(NSNotFound, 0);
  heard_range r = heard_unit_at(w->heard->tree, node_id, i, HEARD_LETTER);
  return NSMakeRange((NSUInteger)r.from, (NSUInteger)(r.to - r.from));
}
- (NSRange)accessibilityStyleRangeForIndex:(NSInteger)i { return self.accessibilityVisibleCharacterRange; }
- (NSRange)accessibilityRangeForPosition:(NSPoint)p {
  if (![self textNode]) return NSMakeRange(NSNotFound, 0);
  p = [w->view convertPoint:[w->window convertPointFromScreen:p] fromView:nil];
  return [self accessibilityRangeForIndex:heard_letter_at(w->heard->tree, node_id, p.x, p.y)];
}
- (NSRect)accessibilityFrameForRange:(NSRange)r {
  if (![self textNode] || r.location == NSNotFound) return NSZeroRect;
  uint32_t many;
  double *boxes = heard_range_boxes(w->heard->tree, node_id, (heard_range){(long)r.location, (long)NSMaxRange(r)}, &many);
  if (!many) return self.accessibilityFrame;
  // (NSUnionRect leaves out what has no width, as a caret.)
  double x = INFINITY, y = INFINITY, right = -INFINITY, bottom = -INFINITY;
  for (uint32_t i = 0; i < many; i++) {
    const double *b = boxes + 4 * i;
    x = fmin(x, b[0]), y = fmin(y, b[1]), right = fmax(right, b[0] + b[2]), bottom = fmax(bottom, b[1] + b[3]);
  }
  free(boxes);
  return on_screen(w, (double[]){x, y, right - x, bottom - y});
}

// Rows. Only those that are there have an element; how many there are in all is said by numbers.
- (NSArray *)accessibilityRows {
  NSMutableArray *all = [NSMutableArray array];
  const heard_node *n = [self node];
  if (n && table_is(n)) collect(w, node_id, HEARD_ROLE_row, all);
  if (n && is_tree(n)) collect_items(w, node_id, all);
  return all;
}
- (NSArray *)accessibilityVisibleRows { return self.accessibilityRows; }
- (NSArray *)accessibilitySelectedRows {
  NSMutableArray *all = [NSMutableArray array];
  for (VuiNode *r in self.accessibilityRows) {
    if (r.accessibilitySelected) [all addObject:r];
  }
  return all;
}
- (NSArray *)accessibilityVisibleCells {
  NSMutableArray *all = [NSMutableArray array];
  for (VuiNode *r in self.accessibilityRows) {
    for (VuiNode *c in r.accessibilityChildren) {
      if (table_is_cell([c node])) [all addObject:c];
    }
  }
  return all;
}
- (NSArray *)accessibilitySelectedCells {
  NSMutableArray *all = [NSMutableArray array];
  for (VuiNode *c in self.accessibilityVisibleCells) {
    if (c.accessibilitySelected) [all addObject:c];
  }
  return all;
}
- (NSInteger)accessibilityRowCount {
  const heard_node *n = [self node];
  if (!n || !table_is(n)) return 0;
  table_grid g = table_read(w->heard->tree, node_id);
  free(g.cells);
  return g.rows;
}
- (NSInteger)accessibilityColumnCount {
  return [self node] ? [named(w, node_id, @"AXARIAColumnCount") integerValue] : 0;
}
- (NSRange)accessibilityRowIndexRange { return range_of([self node] ? cell_of(w, node_id).row : -1); }
- (NSRange)accessibilityColumnIndexRange { return range_of([self node] ? cell_of(w, node_id).column : -1); }
- (id)accessibilityCellForColumn:(NSInteger)column row:(NSInteger)row {
  const heard_node *n = [self node];
  if (!n || !table_is(n)) return nil;
  table_grid g = table_read(w->heard->tree, node_id);
  const table_cell *at = table_at(&g, (int32_t)row, (int32_t)column);
  id cell = at ? node_of(w, at->id) : nil;
  free(g.cells);
  return cell;
}
// A tree is a flat list of rows with levels: what is in one are those after it that lie deeper.
- (NSArray *)accessibilityDisclosedRows {
  NSMutableArray *all = [NSMutableArray array];
  const heard_node *n = [self node];
  if (!n || n->role != HEARD_ROLE_treeitem) return all;
  NSArray *rows = rows_around(w, node_id);
  NSInteger level = self.accessibilityDisclosureLevel;
  for (NSUInteger i = [rows indexOfObject:self] + 1; i < rows.count && [rows[i] accessibilityDisclosureLevel] > level; i++) {
    if ([rows[i] accessibilityDisclosureLevel] == level + 1) [all addObject:rows[i]];
  }
  return all;
}
- (id)accessibilityDisclosedByRow {
  const heard_node *n = [self node];
  if (!n || n->role != HEARD_ROLE_treeitem) return nil;
  NSArray *rows = rows_around(w, node_id);
  NSInteger level = self.accessibilityDisclosureLevel;
  for (NSUInteger i = MIN([rows indexOfObject:self], rows.count); i-- > 0;) {
    if ([rows[i] accessibilityDisclosureLevel] < level) return rows[i];
  }
  return nil;
}
- (NSArray *)accessibilityColumnHeaderUIElements {
  NSMutableArray *all = [NSMutableArray array];
  const heard_node *n = [self node];
  if (n && table_is(n)) collect(w, node_id, HEARD_ROLE_columnheader, all);
  return all;
}
- (NSArray *)accessibilityRowHeaderUIElements {
  NSMutableArray *all = [NSMutableArray array];
  const heard_node *n = [self node];
  if (n && table_is(n)) collect(w, node_id, HEARD_ROLE_rowheader, all);
  return all;
}
- (NSArray *)accessibilitySelectedChildren {
  NSMutableArray *all = [NSMutableArray array];
  for (VuiNode *c in self.accessibilityChildren) {
    if (c.accessibilitySelected) [all addObject:c];
  }
  return all;
}

- (BOOL)accessibilityPerformPress { return ask(self, VUI_ASK_PRESS, (vui_event){0}); }
- (BOOL)accessibilityPerformIncrement { return ask(self, VUI_ASK_STEP, (vui_event){.b = 1}); }
- (BOOL)accessibilityPerformDecrement { return ask(self, VUI_ASK_STEP, (vui_event){.b = -1}); }
- (BOOL)accessibilityPerformShowMenu { return ask(self, VUI_ASK_MENU, (vui_event){0}); }
- (BOOL)accessibilityPerformCancel { return ask(self, VUI_ASK_DISMISS, (vui_event){0}); }
- (void)setAccessibilityFocused:(BOOL)on {
  if (on) ask(self, VUI_ASK_FOCUS, (vui_event){0});
}
- (void)setAccessibilityExpanded:(BOOL)on { ask(self, on ? VUI_ASK_OPEN : VUI_ASK_CLOSE, (vui_event){0}); }
- (void)setAccessibilityDisclosed:(BOOL)on { self.accessibilityExpanded = on; }
- (void)setAccessibilityValue:(id)value {
  if ([value isKindOfClass:[NSAttributedString class]]) value = [value string];
  if ([value isKindOfClass:[NSNumber class]]) {
    ask(self, VUI_ASK_SET_NUMBER, (vui_event){.x = [value doubleValue]});
  } else if ([value isKindOfClass:[NSString class]]) {
    char *text = vui_copy_of(value);
    if (!ask(self, VUI_ASK_SET_TEXT, (vui_event){.text = text})) free(text);
  }
}
- (void)setAccessibilitySelectedTextRange:(NSRange)r {
  if (r.location == NSNotFound || !ask(self, VUI_ASK_SELECT, (vui_event){.x = r.location, .y = NSMaxRange(r)})) return;
  w->heard->chosen_in = node_id;
  w->heard->chosen = r;
}
// What is from there to there becomes `text`, as if it were typed.
- (BOOL)replace:(NSRange)r with:(NSString *)text {
  if (r.location == NSNotFound) return NO;
  char *mine = vui_copy_of(text);
  BOOL can = ask(self, VUI_ASK_REPLACE, (vui_event){.x = r.location, .y = NSMaxRange(r), .text = mine});
  if (!can) free(mine);
  return can;
}
// Dictation, a braille display and VoiceOver put their words in this way, and set the selection just before.
- (void)setAccessibilitySelectedText:(NSString *)text {
  if (![self node]) return;
  [self replace:w->heard->chosen_in == node_id ? w->heard->chosen : self.accessibilitySelectedTextRange with:text ?: @""];
}
// The same at any place, as WebKit has it (its CocoaAccessibilityConstants.h): a name of no header of Apple's, with a dictionary.
- (NSArray *)accessibilityParameterizedAttributeNames {
  NSArray *all = [super accessibilityParameterizedAttributeNames] ?: @[];
  return [self node] && heard_may(w->heard->tree, node_id, VUI_ASK_REPLACE, 0) ? [all arrayByAddingObject:@"AXReplaceRangeWithText"] : all;
}
- (id)accessibilityAttributeValue:(NSString *)name forParameter:(id)p {
  if (![name isEqual:@"AXReplaceRangeWithText"]) return [super accessibilityAttributeValue:name forParameter:p];
  if (![p isKindOfClass:[NSDictionary class]]) return @NO;
  id at = p[@"AXReplacementRange"], text = p[@"AXReplacementText"] ?: p[@"AXReplacementString"];
  if (![at isKindOfClass:[NSValue class]] || strcmp([at objCType], @encode(NSRange)) || ![text isKindOfClass:[NSString class]]) return @NO;
  return @([self replace:[at rangeValue] with:text]);
}
- (NSArray<NSAccessibilityCustomAction *> *)accessibilityCustomActions {
  const heard_node *n = [self node];
  uint32_t many;
  const char *at = n ? heard_list(n, HEARD_ACTIONS, &many) : NULL;
  if (!at) return nil;
  NSMutableArray *all = [NSMutableArray arrayWithCapacity:many];
  for (uint32_t i = 0; i < many; i++, at += heard_text_size(at)) {
    // It keeps the node, which may be gone when it is asked for.
    [all addObject:[[[NSAccessibilityCustomAction alloc] initWithName:vui_string(at + 4)
                                                               handler:^{
                                                                 return ask(self, VUI_ASK_NAMED, (vui_event){.b = (int32_t)i});
                                                               }] autorelease]];
  }
  return all;
}

// What isn't said has to be refused, or a reader says "not selected" of all that can't be.
- (BOOL)isAccessibilitySelectorAllowed:(SEL)s {
  const heard_node *n = [self node];
  if (!n) return NO;
  const int32_t can = offers(n);
  if (s == @selector(accessibilityPerformPress)) return (can & VUI_ASK_PRESS) != 0;
  if (s == @selector(accessibilityPerformIncrement) || s == @selector(accessibilityPerformDecrement)) return (can & VUI_ASK_STEP) != 0;
  if (s == @selector(accessibilityPerformShowMenu)) return (can & VUI_ASK_MENU) != 0;
  if (s == @selector(accessibilityPerformCancel)) return (can & VUI_ASK_DISMISS) != 0;
  if (s == @selector(setAccessibilityFocused:)) return (can & VUI_ASK_FOCUS) != 0;
  if (s == @selector(setAccessibilityValue:)) return (can & (VUI_ASK_SET_NUMBER | VUI_ASK_SET_TEXT)) != 0;
  if (s == @selector(setAccessibilitySelectedText:)) {
    return heard_may(w->heard->tree, node_id, VUI_ASK_REPLACE, 0) && (n->parts & HEARD_SELECTION || w->heard->chosen_in == node_id);
  }
  if (s == @selector(setAccessibilitySelectedTextRange:)) return (can & VUI_ASK_SELECT) != 0;
  int row = [WORDS[n->role].role isEqual:@"AXRow"];
  if (s == @selector(setAccessibilityExpanded:)) return (can & (VUI_ASK_OPEN | VUI_ASK_CLOSE)) != 0;
  if (s == @selector(setAccessibilityDisclosed:)) return row && (can & (VUI_ASK_OPEN | VUI_ASK_CLOSE)) != 0;
  if (s == @selector(isAccessibilityExpanded)) return HEARD_STATE(n, EXPANDED) != 0;
  if (s == @selector(isAccessibilityDisclosed)) return row && HEARD_STATE(n, EXPANDED) != 0;
  if (s == @selector(accessibilityDisclosureLevel)) return n->role == HEARD_ROLE_treeitem || (row && n->parts & HEARD_LEVEL);
  if (s == @selector(accessibilityIndex)) return row && n->parts & HEARD_INDEX;
  if (s == @selector(isAccessibilitySelected)) return HEARD_STATE(n, SELECTED) != 0;
  if (s == @selector(isAccessibilityRequired)) return HEARD_STATE(n, REQUIRED) != 0;
  if (s == @selector(isAccessibilityModal)) return HEARD_STATE(n, MODAL) != 0;
  if (s == @selector(accessibilityOrientation)) return HEARD_STATE(n, TURNED) != 0;
  if (s == @selector(accessibilitySortDirection)) return HEARD_STATE(n, SORTED) != 0;
  if (s == @selector(accessibilitySelectedTextRange)) return (n->parts & HEARD_SELECTION) != 0;
  if (s == @selector(accessibilityColumnHeaderUIElements) || s == @selector(accessibilityRowHeaderUIElements)) return table_is(n);
  if (s == @selector(accessibilityNumberOfCharacters) || s == @selector(accessibilityVisibleCharacterRange) ||
      s == @selector(accessibilityStringForRange:) || s == @selector(accessibilityAttributedStringForRange:) ||
      s == @selector(accessibilityLineForIndex:) || s == @selector(accessibilityRangeForLine:) ||
      s == @selector(accessibilityRangeForIndex:) || s == @selector(accessibilityStyleRangeForIndex:) ||
      s == @selector(accessibilityRangeForPosition:) || s == @selector(accessibilityFrameForRange:)) return is_text(n);
  if (s == @selector(accessibilitySelectedText) || s == @selector(accessibilityInsertionPointLineNumber)) return (n->parts & HEARD_SELECTION) != 0;
  int rows = table_is(n) || n->role == HEARD_ROLE_tree;
  if (s == @selector(accessibilityRows) || s == @selector(accessibilityVisibleRows) || s == @selector(accessibilitySelectedRows)) return rows;
  if (s == @selector(accessibilityRowCount) || s == @selector(accessibilityColumnCount) || s == @selector(accessibilityVisibleCells) ||
      s == @selector(accessibilitySelectedCells) || s == @selector(accessibilityCellForColumn:row:)) return table_is(n);
  if (s == @selector(accessibilityRowIndexRange) || s == @selector(accessibilityColumnIndexRange)) return table_is_cell(n);
  if (s == @selector(accessibilityDisclosedRows) || s == @selector(accessibilityDisclosedByRow)) return n->role == HEARD_ROLE_treeitem;
  if (s == @selector(accessibilityMinValue)) return (n->parts & HEARD_MIN) != 0;
  if (s == @selector(accessibilityMaxValue)) return (n->parts & HEARD_MAX) != 0;
  if (s == @selector(accessibilityCustomActions)) return n->parts & HEARD_ACTIONS && !HEARD_STATE(n, DISABLED);
  return [super isAccessibilitySelectorAllowed:s];
}

- (NSArray *)accessibilityAttributeNames {
  NSMutableArray *all = [NSMutableArray arrayWithArray:[super accessibilityAttributeNames] ?: @[]];
  if (![self node]) return all;
  for (int i = 0; i < MANY_NAMES; i++) {
    if (named(w, node_id, NAMES[i])) [all addObject:NAMES[i]];
  }
  return all;
}
- (id)accessibilityAttributeValue:(NSString *)name {
  for (int i = 0; i < MANY_NAMES; i++) {
    if ([name isEqual:NAMES[i]]) return [self node] ? named(w, node_id, name) : nil;
  }
  return [super accessibilityAttributeValue:name];
}
- (NSArray *)accessibilityActionNames {
  NSMutableArray *all = [NSMutableArray array];
  const heard_node *n = [self node];
  for (int i = 0; n && i < MANY_ACTS; i++) {
    if (offers(n) & ACTS[i].ask) [all addObject:ACTS[i].name];
  }
  return all;
}
- (void)accessibilityPerformAction:(NSString *)name {
  for (int i = 0; i < MANY_ACTS; i++) {
    if ([name isEqual:ACTS[i].name]) ask(self, ACTS[i].ask, (vui_event){.b = ACTS[i].which});
  }
}
@end

// The view is none itself: what is in it counts as the window's.
@implementation VuiView (Heard)
- (BOOL)isAccessibilityElement { return NO; }
- (NSArray *)accessibilityChildren {
  heard_tree *t = tree_of(w);
  int64_t root = t ? heard_root(t) : 0;
  if (!root) return @[];
  return heard_get(t, root)->role == HEARD_ROLE_window ? children_of(w, root) : @[ node_of(w, root) ];
}
- (id)accessibilityHitTest:(NSPoint)p { return (w ? hit(w, p) : nil) ?: [super accessibilityHitTest:p]; }
- (id)accessibilityFocusedUIElement {
  heard_tree *t = tree_of(w);
  return (t ? node_of(w, focus_of(t)) : nil) ?: [super accessibilityFocusedUIElement];
}
@end

// --- What changed

// `of`: a node, or the view. A ghost's are only written down, for the tests.
static void notify(vui_window *w, id of, NSString *what, NSDictionary *more) {
  if (!w->ghost) {
    NSAccessibilityPostNotificationWithUserInfo(of, what, more);
    return;
  }
  static NSString *const words[][2] = {
      {@"AXFocusedUIElementChanged", @"focus"}, {@"AXValueChanged", @"value"},     {@"AXTitleChanged", @"name"},
      {@"AXLayoutChanged", @"children"},        {@"AXExpandedChanged", @"expanded"}, {@"AXRowExpanded", @"expanded"},
      {@"AXRowCollapsed", @"expanded"},         {@"AXSelectedChildrenChanged", @"selected"},
      {@"AXSelectedRowsChanged", @"selected"},  {@"AXSelectedTextChanged", @"selection"},
      {@"AXUIElementDestroyed", @"gone"},       {@"AXMenuOpened", @"opened"},      {@"AXMenuClosed", @"closed"},
  };
  NSString *word = what;
  for (size_t i = 0; i < sizeof words / sizeof *words; i++) {
    if ([what isEqual:words[i][0]]) word = words[i][1];
  }
  if ([what isEqual:NSAccessibilityAnnouncementRequestedNotification]) {
    int urgent = [more[NSAccessibilityPriorityKey] integerValue] == NSAccessibilityPriorityHigh;
    heard_announced(&w->heard->notices, [more[NSAccessibilityAnnouncementKey] UTF8String], urgent);
    return;
  }
  heard_tree *t = w->heard->tree;
  // Of the view it is said with those that changed.
  for (id e in more[NSAccessibilityUIElementsKey] ?: @[ of ]) {
    heard_notice(&w->heard->notices, t, word.UTF8String, [e isKindOfClass:[VuiNode class]] ? ((VuiNode *)e)->node_id : t ? heard_root(t) : 0);
  }
}

typedef struct {
  vui_window *w;
  int layout;              // what is there changed, or where a reader could go
  NSMutableArray *parents; // whose children did
  int64_t selected_in;     // the last whose selection was told
  int focus;               // the reader has to go elsewhere
} taking;

static void selected_in(taking *k, int64_t id) {
  heard_tree *t = k->w->heard->tree;
  const heard_node *in = heard_get(t, id);
  // A row group is no place of its own.
  while (in && (in->role == HEARD_ROLE_rowgroup || in->role == HEARD_ROLE_row)) in = heard_get(t, id = heard_parent(t, id));
  if (!in || k->selected_in == id) return;
  k->selected_in = id;
  notify(k->w, node_of(k->w, id), in->role == HEARD_ROLE_tree || table_is(in) ? NSAccessibilitySelectedRowsChangedNotification
                                                                              : NSAccessibilitySelectedChildrenChangedNotification, nil);
}
static void told(void *context, int64_t id, uint32_t changes, void **skin) {
  taking *k = changes == HEARD_IS_GONE ? NULL : context;
  VuiNode *node = *skin;
  if (changes == HEARD_IS_GONE) {
    // (`context` is the window: when it closes too.)
    if (!node) return;
    vui_window *w = node->w;
    if (heard_get(w->heard->tree, id)->role == HEARD_ROLE_menu) notify(w, node, @"AXMenuClosed", nil);
    notify(w, node, NSAccessibilityUIElementDestroyedNotification, nil);
    node->w = NULL;
    *skin = NULL;
    [node autorelease];
    return;
  }
  vui_window *w = k->w;
  heard_tree *t = w->heard->tree;
  const heard_node *n = heard_get(t, id);
  if (id == w->heard->chosen_in && changes & (HEARD_NEW_SELECTION | HEARD_NEW_VALUE)) w->heard->chosen_in = 0;
  if (changes & HEARD_NEW_FOCUS) {
    k->focus = 1;
    return;
  }
  // A paragraph is a part of its field's value, which is told of.
  if (n->role == HEARD_ROLE_paragraph) return;
  if (is_field(n)) changes &= ~(uint32_t)HEARD_NEW_CHILDREN;
  if (changes & (HEARD_IS_NEW | HEARD_NEW_CHILDREN | HEARD_NEW_STATE)) k->layout = 1;
  if (changes & HEARD_NEW_CHILDREN && !(changes & HEARD_IS_NEW)) [k->parents addObject:node_of(w, id) ?: w->view];
  if (changes & HEARD_IS_NEW && n->role == HEARD_ROLE_menu) notify(w, node_of(w, id), @"AXMenuOpened", nil);
  if (changes & HEARD_IS_NEW) return;
  if (changes & HEARD_NEW_ACTIVE) {
    const char *active = heard_part(n, HEARD_ACTIVE);
    int64_t to = active ? *(const int64_t *)active : 0;
    if (id == heard_focus(t) && focus_of(t) != id) k->focus = 1;
    else if (heard_get(t, to)) selected_in(k, heard_parent(t, to));
  }
  if (changes & HEARD_NEW_SELECTED) selected_in(k, heard_parent(t, id));
  // Nobody can watch a node that nobody asked for yet.
  if (!node) return;
  if (changes & HEARD_NEW_NAME) notify(w, node, NSAccessibilityTitleChangedNotification, nil);
  if (changes & HEARD_NEW_VALUE) notify(w, node, NSAccessibilityValueChangedNotification, nil);
  if (changes & HEARD_NEW_SELECTION) notify(w, node, NSAccessibilitySelectedTextChangedNotification, nil);
  if (changes & HEARD_NEW_EXPANDED) {
    int open = HEARD_STATE(n, EXPANDED) == 2;
    NSString *row = open ? NSAccessibilityRowExpandedNotification : NSAccessibilityRowCollapsedNotification;
    notify(w, node, [WORDS[n->role].role isEqual:@"AXRow"] ? row : @"AXExpandedChanged", nil);
  }
}

static void speak(vui_window *w, NSString *text, int urgent) {
  if (!text.length) return;
  NSDictionary *more = @{
    NSAccessibilityAnnouncementKey : text,
    NSAccessibilityPriorityKey : @(urgent ? NSAccessibilityPriorityHigh : NSAccessibilityPriorityMedium)
  };
  notify(w, w->window, NSAccessibilityAnnouncementRequestedNotification, more);
  if (w->ghost) {
    heard_words *all = &w->heard->announced;
    if (all->length) heard_write(all, "\n");
    if (urgent) heard_write(all, "! ");
    heard_write(all, [text stringByReplacingOccurrencesOfString:@"\n" withString:@" "].UTF8String);
  }
}
static void live(void *context, const char *text, int urgent) { speak(((taking *)context)->w, vui_string(text), urgent); }

void vui_window_heard(vui_window *w, const void *bytes, int64_t length) {
  if (!w->heard->listens) return;
  @autoreleasepool {
    if (!w->heard->tree) w->heard->tree = heard_open();
    taking k = {.w = w, .parents = [NSMutableArray array]};
    heard_take(w->heard->tree, bytes, (size_t)length, told, live, &k);
    if (k.layout) {
      NSDictionary *more = k.parents.count ? @{NSAccessibilityUIElementsKey : k.parents} : nil;
      notify(w, w->view, NSAccessibilityLayoutChangedNotification, more);
    }
    // Last, when the reader knows what there is to come to.
    if (k.focus) {
      int64_t at = focus_of(w->heard->tree);
      notify(w, at ? node_of(w, at) : w->view, NSAccessibilityFocusedUIElementChangedNotification, nil);
    }
  }
}
void vui_window_announce(vui_window *w, const char *text, int32_t urgent) {
  if (!w->heard->listens) return;
  @autoreleasepool {
    speak(w, vui_string(text), urgent);
  }
}

// --- Tests: what comes back through AppKit's interface, in our words again.

void vui_test_reader(vui_window *w, int32_t on) {
  @autoreleasepool {
    tell(w, on != 0);
    if (!on) deafen(w);
  }
}

static id attribute(id of, NSString *name) {
  return [[of accessibilityAttributeNames] containsObject:name] ? [of accessibilityAttributeValue:name] : nil;
}
// The role again. `in`: what it is in, of ours.
static const char *role_back(id e, const char *in, NSSet *heads, NSSet *sides) {
  NSString *role = [e accessibilityRole], *sub = [e accessibilitySubrole];
  if ([role isEqual:@"AXCell"]) return [heads containsObject:e] ? "columnheader" : [sides containsObject:e] ? "rowheader" : "cell";
  if ([role isEqual:@"AXTextArea"] || ([role isEqual:@"AXTextField"] && ![sub isEqual:@"AXSearchField"])) return "textbox";
  if ([role isEqual:@"AXPopUpButton"]) return "combobox";
  if ([role isEqual:@"AXTable"]) return "table";
  if ([role isEqual:@"AXStaticText"]) return !strcmp(in, "listbox") ? "option" : "text";
  if ([role isEqual:@"AXGroup"] && !sub) return !strcmp(in, "list") ? "listitem" : "rowgroup";
  if ([role isEqual:@"AXMenuItem"]) {
    NSString *mark = attribute(e, @"AXMenuItemMarkChar");
    return !mark ? "menuitem" : [mark isEqual:@"•"] ? "menuitemradio" : "menuitemcheckbox";
  }
  for (uint32_t i = 0; i < HEARD_ROLE_COUNT; i++) {
    if ([role isEqual:WORDS[i].role] && (sub == WORDS[i].sub || [sub isEqual:WORDS[i].sub])) return heard_role_name(i);
  }
  return "?";
}
// The words live as long as the pool.
static const char *utf8(NSString *s) { return s.length ? s.UTF8String : NULL; }
static int may(id e, SEL s) { return [e isAccessibilitySelectorAllowed:s]; }

typedef struct {
  heard_words out;
  int boxes;
  vui_window *w;
  NSSet *heads, *sides;
  NSNumber *columns; // of the table around
  id table;          // it, or the tree around
} walking;

static void said_of(id e, const char *role, NSArray *children, walking *k) {
  heard_said s = {.role = role, .name = utf8([e accessibilityLabel]) ?: utf8([e accessibilityTitle])};
  id value = [e accessibilityValue];
  int row = !strcmp(role, "row"), cell = [[e accessibilityRole] isEqual:@"AXCell"], tab = !strcmp(role, "tab");
  int number = [value isKindOfClass:[NSNumber class]];
  if ([[e accessibilityRole] isEqual:@"AXStaticText"]) s.name = utf8(value);
  else if (!strcmp(role, "heading")) s.has_level = number, s.level = [value intValue];
  else if (!strcmp(role, "textbox") || !strcmp(role, "searchbox")) s.text = utf8(value);
  else if (number && ([@[ @"AXCheckBox", @"AXRadioButton" ] containsObject:[e accessibilityRole]] || attribute(e, @"AXMenuItemMarkChar"))) {
    if (!tab) s.checked = [value intValue] + 1;
  } else if (number) s.has_value = 1, s.value = [value doubleValue];
  else s.said = utf8(value);
  if ([e accessibilityValueDescription]) s.said = utf8([e accessibilityValueDescription]);
  s.placeholder = utf8([e accessibilityPlaceholderValue]);
  s.description = utf8([e accessibilityHelp]);
  if (may(e, @selector(accessibilityMinValue))) s.has_min = 1, s.min = [[e accessibilityMinValue] doubleValue];
  if (may(e, @selector(accessibilityMaxValue))) s.has_max = 1, s.max = [[e accessibilityMaxValue] doubleValue];
  if (may(e, @selector(isAccessibilityExpanded))) s.expanded = [e isAccessibilityExpanded] ? 2 : 1;
  if (may(e, @selector(isAccessibilitySelected))) s.selected = [e isAccessibilitySelected] ? 2 : 1;
  if (may(e, @selector(accessibilityDisclosureLevel))) s.has_level = 1, s.level = (int)[e accessibilityDisclosureLevel] + 1;
  if (may(e, @selector(accessibilityOrientation))) {
    s.turned = [e accessibilityOrientation] == NSAccessibilityOrientationVertical ? "vertical" : "horizontal";
  }
  if (may(e, @selector(accessibilitySortDirection))) {
    s.sorted = [e accessibilitySortDirection] == NSAccessibilitySortDirectionAscending ? "ascending" : "descending";
  }
  NSNumber *place = attribute(e, row ? @"AXARIARowIndex" : cell ? @"AXARIAColumnIndex" : @"AXARIAPosInSet");
  if (place) s.has_index = 1, s.index = place.intValue - 1;
  NSNumber *size = row ? k->columns : attribute(e, @"AXARIARowCount");
  if (!size && children.count) size = attribute(children[0], @"AXARIASetSize");
  if (size) s.has_count = 1, s.count = size.intValue;
  s.popup = utf8(attribute(e, @"AXPopupValue"));
  s.live = utf8(attribute(e, @"AXARIALive"));
  s.busy = [attribute(e, @"AXElementBusy") boolValue];
  s.disabled = ![e isAccessibilityEnabled];
  s.invalid = [attribute(e, @"AXInvalid") isEqual:@"true"];
  s.required = may(e, @selector(isAccessibilityRequired)) && [e isAccessibilityRequired];
  s.read_only = !strcmp(role, "textbox") && !may(e, @selector(setAccessibilityValue:));
  s.modal = may(e, @selector(isAccessibilityModal)) && [e isAccessibilityModal];
  s.multiple = [attribute(e, @"AXIsMultiSelectable") boolValue];
  s.multiline = [[e accessibilityRole] isEqual:@"AXTextArea"];
  s.secret = [[e accessibilitySubrole] isEqual:@"AXSecureTextField"] && [e isAccessibilityProtectedContent];
  id active = attribute(e, @"AXActiveElement");
  if (active) s.active = utf8([active accessibilityLabel]) ?: utf8([active accessibilityValue]);
  if (may(e, @selector(accessibilitySelectedTextRange))) {
    NSRange r = [e accessibilitySelectedTextRange];
    s.has_selection = 1, s.from = (long)r.location, s.to = (long)NSMaxRange(r);
  }
  s.focused = [e isAccessibilityFocused];
  NSArray<NSAccessibilityCustomAction *> *acts = may(e, @selector(accessibilityCustomActions)) ? [e accessibilityCustomActions] : nil;
  const char *actions[16];
  for (NSAccessibilityCustomAction *a in acts) {
    if (s.many_actions < 16) actions[s.many_actions++] = a.name.UTF8String;
  }
  s.actions = actions;
  // The k->out line is written while all these words live.
  heard_line(&k->out, 0, &s);
}
// What a reader asks for in two ways has to agree: a row, a cell, the lines and letters of a text. NULL: it does; else what is
// wrong, which is said instead of the role. `table`: the table or tree around.
static const char *amiss(id e, id table) {
  NSString *role = [e accessibilityRole];
  if ([role isEqual:@"AXRow"]) {
    if (![[table accessibilityRows] containsObject:e]) return "no row";
    id by = [e accessibilityDisclosedByRow];
    if ([[table accessibilityRole] isEqual:@"AXOutline"] && !by != !([e accessibilityDisclosureLevel] > 0)) return "row under nobody";
    if (by && ![[by accessibilityDisclosedRows] containsObject:e]) return "row under another";
  }
  if ([role isEqual:@"AXCell"]) {
    NSRange column = [e accessibilityColumnIndexRange], row = [e accessibilityRowIndexRange];
    if ([table accessibilityCellForColumn:(NSInteger)column.location row:(NSInteger)row.location] != e) return "no cell";
  }
  if (!may(e, @selector(accessibilityStringForRange:))) return NULL;
  NSUInteger many = (NSUInteger)[e accessibilityNumberOfCharacters];
  NSString *all = [e accessibilityValue] ?: @"";
  if (all.length != many || ![[e accessibilityStringForRange:NSMakeRange(0, many)] ?: @"" isEqual:all]) return "other text";
  NSInteger line = 0;
  for (NSUInteger at = 0; at < many; line++) {
    NSRange r = [e accessibilityRangeForLine:line];
    if (r.location != at || !r.length || [e accessibilityLineForIndex:(NSInteger)at] != line) return "wrong line";
    at = NSMaxRange(r);
  }
  for (NSUInteger at = 0; at < many;) {
    NSRange r = [e accessibilityRangeForIndex:(NSInteger)at];
    if (r.location != at || !r.length) return "wrong letter";
    // What isn't laid out, and the end of a line, is nowhere of its own.
    NSRect f = [e accessibilityFrameForRange:r];
    NSRange there = [e accessibilityRangeForPosition:NSMakePoint(NSMidX(f), NSMidY(f))];
    if (NSWidth(f) > 0 && !NSEqualRects(f, [e accessibilityFrame]) && !NSEqualRanges(there, r)) return "letter elsewhere";
    at = NSMaxRange(r);
  }
  return NULL;
}
static void walk(id e, id in, const char *in_role, int indent, walking *k) {
  walking of = *k;
  if ([[e accessibilityRole] isEqual:@"AXTable"]) {
    of.heads = [NSSet setWithArray:[e accessibilityColumnHeaderUIElements]];
    of.sides = [NSSet setWithArray:[e accessibilityRowHeaderUIElements]];
    of.columns = attribute(e, @"AXARIAColumnCount");
  }
  if ([[e accessibilityRole] isEqual:@"AXTable"] || [[e accessibilityRole] isEqual:@"AXOutline"]) of.table = e;
  const char *role = role_back(e, in_role, of.heads, of.sides);
  NSArray *children = [e accessibilityChildren];
  // A child whose parent is another would take a reader elsewhere.
  const char *wrong = [e accessibilityParent] != in ? "lost" : amiss(e, k->table);
  if (wrong) role = wrong;
  heard_words line = {0};
  if (k->boxes) {
    NSRect r = [k->w->view convertRect:[k->w->window convertRectFromScreen:[e accessibilityFrame]] fromView:nil];
    double box[4] = {r.origin.x, r.origin.y, r.size.width, r.size.height};
    for (int i = 0; i < 4; i++) box[i] = round(box[i] * 1000) / 1000; // the screen's corner may be anywhere
    const char *name = utf8([e accessibilityLabel]) ?: utf8([e accessibilityTitle]);
    if ([[e accessibilityRole] isEqual:@"AXStaticText"]) name = utf8([e accessibilityValue]);
    heard_box_line(&line, 0, role, name, box);
  } else {
    walking one = of;
    one.out = line;
    said_of(e, role, children, &one);
    line = one.out;
  }
  if (k->out.length) heard_write(&k->out, "\n");
  for (int i = 0; i < indent; i++) heard_write(&k->out, "  ");
  heard_write(&k->out, line.text);
  free(line.text);
  of.out = k->out;
  for (id c in children) walk(c, e, role, indent + 1, &of);
  k->out = of.out;
}
// Keeps the words as the last answer of that function. (A string's own UTF8String would go with the pool.)
static const char *answer(vui_window *w, int which, heard_words *words) {
  char **last = &w->heard->answers[which];
  free(*last);
  heard_write(words, "");
  *last = words->text;
  *words = (heard_words){0};
  return *last;
}
// From the window down, as a reader comes: the window is AppKit's own.
static const char *hears(vui_window *w, int boxes) {
  @autoreleasepool {
    NSArray *children = [w->view accessibilityChildren];
    walking k = {.w = w, .boxes = boxes};
    if (children.count) {
      id top = NSAccessibilityUnignoredAncestor(w->view);
      const char *title = utf8([w->window accessibilityTitle]);
      NSSize size = w->view.bounds.size;
      if (boxes) heard_box_line(&k.out, 0, "window", title, (double[]){0, 0, size.width, size.height});
      else heard_line(&k.out, 0, &(heard_said){.role = "window", .name = title});
      for (id c in children) walk(c, top, "window", 1, &k);
    }
    return answer(w, boxes, &k.out);
  }
}
const char *vui_test_hears(vui_window *w) { return hears(w, 0); }
const char *vui_test_hears_boxes(vui_window *w) { return hears(w, 1); }

const char *vui_test_announced(vui_window *w) { return answer(w, 2, &w->heard->announced); }
const char *vui_test_notices(vui_window *w) { return answer(w, 3, &w->heard->notices); }

// The one with that number, found from the view down.
static VuiNode *find_in(NSArray *all, int64_t id) {
  for (VuiNode *e in all) {
    VuiNode *found = e->node_id == id ? e : find_in(e.accessibilityChildren, id);
    if (found) return found;
  }
  return nil;
}
int32_t vui_test_ask(vui_window *w, int64_t number, int32_t what, int32_t which, double x, double y, const char *text) {
  @autoreleasepool {
    VuiNode *e = find_in([w->view accessibilityChildren], number);
    if (!e) return 0;
    switch (what) {
      case VUI_ASK_FOCUS:
        if (!may(e, @selector(setAccessibilityFocused:))) return 0;
        e.accessibilityFocused = YES;
        return 1;
      case VUI_ASK_SET_NUMBER:
      case VUI_ASK_SET_TEXT:
        if (!may(e, @selector(setAccessibilityValue:))) return 0;
        e.accessibilityValue = what == VUI_ASK_SET_NUMBER ? (id)@(x) : (id)vui_string(text);
        return 1;
      case VUI_ASK_SELECT:
        if (!may(e, @selector(setAccessibilitySelectedTextRange:))) return 0;
        e.accessibilitySelectedTextRange = NSMakeRange((NSUInteger)x, (NSUInteger)(y - x));
        return 1;
      case VUI_ASK_REPLACE: {
        // From y to x too, which wraps round and back: the adapter has to refuse that.
        NSRange r = NSMakeRange((NSUInteger)x, (NSUInteger)y - (NSUInteger)x);
        NSString *with = vui_string(text), *any = @"AXReplaceRangeWithText";
        if (may(e, @selector(setAccessibilitySelectedText:)) && NSEqualRanges(r, e.accessibilitySelectedTextRange)) {
          e.accessibilitySelectedText = with;
          return 1;
        }
        if (![[e accessibilityParameterizedAttributeNames] containsObject:any]) return 0;
        return [[e accessibilityAttributeValue:any forParameter:@{
          @"AXReplacementRange" : [NSValue valueWithRange:r],
          @"AXReplacementText" : with
        }] boolValue];
      }
      case VUI_ASK_OPEN:
      case VUI_ASK_CLOSE:
        if (!may(e, @selector(setAccessibilityExpanded:))) return 0;
        e.accessibilityExpanded = what == VUI_ASK_OPEN;
        return 1;
      case VUI_ASK_NAMED: {
        NSArray<NSAccessibilityCustomAction *> *all = e.accessibilityCustomActions;
        return which >= 0 && (NSUInteger)which < all.count && all[(NSUInteger)which].handler();
      }
      // Those that have a method of their own.
      case VUI_ASK_PRESS:
        return may(e, @selector(accessibilityPerformPress)) && [e accessibilityPerformPress];
      case VUI_ASK_STEP:
        if (!may(e, which > 0 ? @selector(accessibilityPerformIncrement) : @selector(accessibilityPerformDecrement))) return 0;
        return which > 0 ? [e accessibilityPerformIncrement] : [e accessibilityPerformDecrement];
      case VUI_ASK_MENU:
        return may(e, @selector(accessibilityPerformShowMenu)) && [e accessibilityPerformShowMenu];
      case VUI_ASK_DISMISS:
        return may(e, @selector(accessibilityPerformCancel)) && [e accessibilityPerformCancel];
    }
    for (int i = 0; i < MANY_ACTS; i++) {
      if (ACTS[i].ask != what || (what == VUI_ASK_SCROLL && ACTS[i].which != which)) continue;
      if (![[e accessibilityActionNames] containsObject:ACTS[i].name]) return 0;
      [e accessibilityPerformAction:ACTS[i].name];
      return 1;
    }
    return 0;
  }
}
