// platform (Mac): one node of the tree as AppKit asks it: each that is asked for becomes a `VuiNode`, which answers from the tree
// alone (heard_mac.h).
#import "heard_mac.h"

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
// What it offers. Of what is disabled only to be shown, as `heard_may` has it: what is refused isn't offered either.
static int32_t offers(const heard_node *n) { return HEARD_STATE(n, DISABLED) ? n->can & VUI_ASK_SHOW : n->can; }
static int is_text(const heard_node *n) { return is_field(n) || n->role == HEARD_ROLE_text; }
static NSRange range_of(int32_t at) { return at < 0 ? NSMakeRange(NSNotFound, 0) : NSMakeRange((NSUInteger)at, 1); }
static BOOL ask(VuiNode *of, int32_t what, vui_event e) {
  heard_tree *t = of->w ? of->w->heard->tree : NULL;
  if (!t || !(what == VUI_ASK_REPLACE ? heard_may_replace(t, of->node_id, (long)e.x, (long)e.y) : heard_may(t, of->node_id, what, e.b))) return NO;
  e.kind = VUI_ASK;
  if (what == VUI_ASK_REPLACE || what == VUI_ASK_SELECT) e.b = heard_number(t);
  e.window = of->w;
  e.a = what;
  e.c = (int32_t)of->node_id;
  e.d = (int32_t)(of->node_id >> 32);
  vui_push(e);
  vui_wake(NULL);
  return YES;
}

// What may be asked of it, by the Mac's names. SCROLL's come with a direction.
const vui_act_word vui_acts[VUI_MANY_ACTS] = {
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

@implementation VuiNode
- (const heard_node *)node { return w && w->heard->tree ? heard_get(w->heard->tree, node_id) : NULL; }
- (BOOL)isAccessibilityElement { return [self node] != NULL; }
- (NSAccessibilityRole)accessibilityRole {
  const heard_node *n = [self node];
  if (!n) return NSAccessibilityUnknownRole;
  if (n->role == HEARD_ROLE_textbox && HEARD_STATE(n, MULTILINE)) return NSAccessibilityTextAreaRole;
  if (n->role == HEARD_ROLE_combobox && !is_field(n)) return NSAccessibilityPopUpButtonRole;
  return vui_role_words[n->role].role;
}
- (NSAccessibilitySubrole)accessibilitySubrole {
  const heard_node *n = [self node];
  if (!n) return nil;
  if (HEARD_STATE(n, SECRET)) return NSAccessibilitySecureTextFieldSubrole;
  return vui_role_words[n->role].sub;
}
- (NSString *)accessibilityRoleDescription {
  return NSAccessibilityRoleDescription(self.accessibilityRole, self.accessibilitySubrole);
}
- (id)accessibilityParent {
  if (![self node]) return nil;
  int64_t in = heard_parent(w->heard->tree, node_id);
  return (in ? vui_node_of(w, in) : nil) ?: NSAccessibilityUnignoredAncestor(w->view);
}
- (NSArray *)accessibilityChildren { return [self node] ? vui_nodes_in(w, node_id) : @[]; }
- (id)accessibilityWindow { return [self node] ? w->window : nil; }
- (id)accessibilityTopLevelUIElement { return [self node] ? w->window : nil; }
- (NSRect)accessibilityFrame {
  if (![self node]) return NSZeroRect;
  double box[4];
  heard_box(w->heard->tree, node_id, box);
  return vui_on_screen(w, box);
}
- (id)accessibilityHitTest:(NSPoint)p { return [self node] ? vui_node_at(w, p) : nil; }
- (id)accessibilityFocusedUIElement {
  return [self node] ? vui_node_of(w, vui_focus_of(w->heard->tree)) : nil;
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
  return [self node] ? vui_level_of(w->heard->tree, node_id) - 1 : 0;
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
- (BOOL)isAccessibilityFocused { return [self node] && vui_focus_of(w->heard->tree) == node_id; }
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
  NSRange told = NSMakeRange((NSUInteger)r.from, (NSUInteger)(r.to - r.from));
  // Letters are told of fields only: of any other text that is all of it, which a reader would spell as one.
  NSString *all = self.accessibilityValue;
  NSRange one = i >= 0 && (NSUInteger)i < all.length ? [all rangeOfComposedCharacterSequenceAtIndex:(NSUInteger)i] : told;
  return one.length < told.length ? one : told;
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
  if (!many) return self.accessibilityFrame; // (Then `boxes` is NULL.)
  // (NSUnionRect leaves out what has no width, as a caret.)
  double x = INFINITY, y = INFINITY, right = -INFINITY, bottom = -INFINITY;
  for (uint32_t i = 0; i < many; i++) {
    const double *b = boxes + 4 * i;
    x = fmin(x, b[0]), y = fmin(y, b[1]), right = fmax(right, b[0] + b[2]), bottom = fmax(bottom, b[1] + b[3]);
  }
  free(boxes);
  return vui_on_screen(w, (double[]){x, y, right - x, bottom - y});
}

// Rows. Only those that are there have an element; how many there are in all is said by numbers.
- (NSArray *)accessibilityRows {
  NSMutableArray *all = [NSMutableArray array];
  const heard_node *n = [self node];
  if (n && table_is(n)) vui_nodes_with(w, node_id, HEARD_ROLE_row, all);
  if (n && is_tree(n)) vui_items_in(w, node_id, all);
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
  return [self node] ? [vui_named(w, node_id, @"AXARIAColumnCount") integerValue] : 0;
}
- (NSRange)accessibilityRowIndexRange { return range_of([self node] ? vui_cell_of(w, node_id).row : -1); }
- (NSRange)accessibilityColumnIndexRange { return range_of([self node] ? vui_cell_of(w, node_id).column : -1); }
- (id)accessibilityCellForColumn:(NSInteger)column row:(NSInteger)row {
  const heard_node *n = [self node];
  if (!n || !table_is(n)) return nil;
  table_grid g = table_read(w->heard->tree, node_id);
  const table_cell *at = table_at(&g, (int32_t)row, (int32_t)column);
  id cell = at ? vui_node_of(w, at->id) : nil;
  free(g.cells);
  return cell;
}
// A tree is a flat list of rows with levels: what is in one are those after it that lie deeper.
- (NSArray *)accessibilityDisclosedRows {
  NSMutableArray *all = [NSMutableArray array];
  const heard_node *n = [self node];
  if (!n || n->role != HEARD_ROLE_treeitem) return all;
  NSArray *rows = vui_rows_around(w, node_id);
  NSInteger level = self.accessibilityDisclosureLevel;
  for (NSUInteger i = [rows indexOfObject:self] + 1; i < rows.count && [rows[i] accessibilityDisclosureLevel] > level; i++) {
    if ([rows[i] accessibilityDisclosureLevel] == level + 1) [all addObject:rows[i]];
  }
  return all;
}
- (id)accessibilityDisclosedByRow {
  const heard_node *n = [self node];
  if (!n || n->role != HEARD_ROLE_treeitem) return nil;
  NSArray *rows = vui_rows_around(w, node_id);
  NSInteger level = self.accessibilityDisclosureLevel;
  for (NSUInteger i = MIN([rows indexOfObject:self], rows.count); i-- > 0;) {
    if ([rows[i] accessibilityDisclosureLevel] < level) return rows[i];
  }
  return nil;
}
- (NSArray *)accessibilityColumnHeaderUIElements {
  NSMutableArray *all = [NSMutableArray array];
  const heard_node *n = [self node];
  if (n && table_is(n)) vui_nodes_with(w, node_id, HEARD_ROLE_columnheader, all);
  return all;
}
- (NSArray *)accessibilityRowHeaderUIElements {
  NSMutableArray *all = [NSMutableArray array];
  const heard_node *n = [self node];
  if (n && table_is(n)) vui_nodes_with(w, node_id, HEARD_ROLE_rowheader, all);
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
  int row = [vui_role_words[n->role].role isEqual:@"AXRow"];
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
  for (int i = 0; i < VUI_MANY_NAMES; i++) {
    if (vui_named(w, node_id, vui_names[i])) [all addObject:vui_names[i]];
  }
  return all;
}
- (id)accessibilityAttributeValue:(NSString *)name {
  for (int i = 0; i < VUI_MANY_NAMES; i++) {
    if ([name isEqual:vui_names[i]]) return [self node] ? vui_named(w, node_id, name) : nil;
  }
  return [super accessibilityAttributeValue:name];
}
- (NSArray *)accessibilityActionNames {
  NSMutableArray *all = [NSMutableArray array];
  const heard_node *n = [self node];
  for (int i = 0; n && i < VUI_MANY_ACTS; i++) {
    if (offers(n) & vui_acts[i].ask) [all addObject:vui_acts[i].name];
  }
  return all;
}
- (void)accessibilityPerformAction:(NSString *)name {
  for (int i = 0; i < VUI_MANY_ACTS; i++) {
    if ([name isEqual:vui_acts[i].name]) ask(self, vui_acts[i].ask, (vui_event){.b = vui_acts[i].which});
  }
}
@end

// The view is none itself: what is in it counts as the window's.
@implementation VuiView (Heard)
- (BOOL)isAccessibilityElement { return NO; }
- (NSArray *)accessibilityChildren {
  heard_tree *t = vui_tree_of(w);
  int64_t root = t ? heard_root(t) : 0;
  if (!root) return @[];
  return heard_get(t, root)->role == HEARD_ROLE_window ? vui_nodes_in(w, root) : @[ vui_node_of(w, root) ];
}
- (id)accessibilityHitTest:(NSPoint)p { return (w ? vui_node_at(w, p) : nil) ?: [super accessibilityHitTest:p]; }
- (id)accessibilityFocusedUIElement {
  heard_tree *t = vui_tree_of(w);
  return (t ? vui_node_of(w, vui_focus_of(t)) : nil) ?: [super accessibilityFocusedUIElement];
}
@end
