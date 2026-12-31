// platform (Mac): which nodes a screen reader can come to, and what they are and say in the Mac's words (heard_mac.h).
#import "heard_mac.h"

// The Mac's words for our roles, and what is said beside them. As WebKit and Chromium have them, whose pages VoiceOver knows.
const vui_role_word vui_role_words[HEARD_ROLE_COUNT] = {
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

id vui_node_of(vui_window *w, int64_t id) {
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
    [w->heard->going addObject:made];
  }
  return (VuiNode *)*skin;
}
NSArray *vui_nodes_in(vui_window *w, int64_t id) {
  uint32_t many;
  int64_t *in = heard_shown(w->heard->tree, id, &many);
  NSMutableArray *all = [NSMutableArray arrayWithCapacity:many];
  for (uint32_t i = 0; i < many; i++) [all addObject:vui_node_of(w, in[i])];
  free(in);
  return all;
}
void vui_nodes_with(vui_window *w, int64_t id, uint32_t role, NSMutableArray *into) {
  uint32_t many;
  int64_t *in = heard_shown(w->heard->tree, id, &many);
  for (uint32_t i = 0; i < many; i++) {
    if (heard_get(w->heard->tree, in[i])->role == role) [into addObject:vui_node_of(w, in[i])];
    else vui_nodes_with(w, in[i], role, into);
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
int vui_level_of(const heard_tree *t, int64_t id) {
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
void vui_items_in(vui_window *w, int64_t id, NSMutableArray *into) {
  uint32_t many;
  int64_t *in = heard_shown(w->heard->tree, id, &many);
  for (uint32_t i = 0; i < many; i++) {
    if (is_item(heard_get(w->heard->tree, in[i]))) [into addObject:vui_node_of(w, in[i])];
    vui_items_in(w, in[i], into);
  }
  free(in);
}
NSArray *vui_rows_around(vui_window *w, int64_t id) {
  NSMutableArray *all = [NSMutableArray array];
  while ((id = heard_parent(w->heard->tree, id)) && !is_tree(heard_get(w->heard->tree, id))) {}
  if (id) vui_items_in(w, id, all);
  return all;
}
static int counts(const heard_node *n) { return (n->parts & HEARD_COUNT) != 0; }
static int is_row(const heard_node *n) { return n->role == HEARD_ROLE_row; }
table_cell vui_cell_of(vui_window *w, int64_t id) {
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

NSRect vui_on_screen(vui_window *w, const double box[4]) {
  return [w->window convertRectToScreen:[w->view convertRect:NSMakeRect(box[0], box[1], box[2], box[3]) toView:nil]];
}
id vui_node_at(vui_window *w, NSPoint p) {
  heard_tree *t = vui_tree_of(w);
  if (!t) return nil;
  p = [w->view convertPoint:[w->window convertPointFromScreen:p] fromView:nil];
  return vui_node_of(w, heard_at(t, p.x, p.y));
}
int64_t vui_focus_of(heard_tree *t) {
  int64_t id = heard_focus(t);
  const heard_node *n = heard_get(t, id);
  const char *active = n && !is_field(n) && n->role != HEARD_ROLE_combobox ? heard_part(n, HEARD_ACTIVE) : NULL;
  return active && heard_get(t, *(const int64_t *)active) ? *(const int64_t *)active : id;
}


// What has no method of NSAccessibility's, only a name.
NSString *const vui_names[VUI_MANY_NAMES] = {
    @"AXInvalid",          @"AXElementBusy",        @"AXHasPopup",      @"AXPopupValue",     @"AXARIALive",
    @"AXARIAPosInSet",     @"AXARIASetSize",        @"AXARIARowCount",  @"AXARIAColumnCount", @"AXARIARowIndex",
    @"AXARIAColumnIndex",  @"AXMenuItemMarkChar",   @"AXActiveElement", @"AXIsMultiSelectable",
    @"AXKeyShortcutsValue",
};
id vui_named(vui_window *w, int64_t id, NSString *name) {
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
  // (As they are in the web's aria-keyshortcuts: https://w3c.github.io/core-aam/#ariaKeyshortcuts.)
  if ([name isEqual:@"AXKeyShortcutsValue"]) {
    uint32_t bytes;
    const char *keys = heard_text(n, HEARD_KEYS, &bytes);
    return keys ? vui_string(keys) : nil;
  }
  if ([name isEqual:@"AXIsMultiSelectable"]) return HEARD_STATE(n, MULTIPLE) ? @YES : nil;
  if ([name isEqual:@"AXMenuItemMarkChar"]) {
    if (!is_checked(n) || !vui_role_words[n->role].role || ![vui_role_words[n->role].role isEqual:@"AXMenuItem"]) return nil;
    return HEARD_STATE(n, CHECKED) < 2 ? @"" : n->role == HEARD_ROLE_menuitemradio ? @"•" : @"✓";
  }
  if ([name isEqual:@"AXActiveElement"]) {
    const char *active = heard_part(n, HEARD_ACTIVE);
    return active ? vui_node_of(w, *(const int64_t *)active) : nil;
  }
  // Which of how many. A list's rows that aren't there have no node, so nobody can count them.
  int row = is_row(n), cell = table_is_cell(n);
  if ([name isEqual:@"AXARIARowCount"]) return table_is(n) ? whole_of(n, HEARD_COUNT, 0) : nil;
  if ([name isEqual:@"AXARIARowIndex"] || [name isEqual:@"AXARIAColumnIndex"]) {
    if (!cell && !(row && [name isEqual:@"AXARIARowIndex"])) return nil;
    // (A row may have no cells yet.)
    if (row && n->parts & HEARD_INDEX) return whole_of(n, HEARD_INDEX, 1);
    table_cell at = vui_cell_of(w, id);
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
