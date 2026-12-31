// platform (Mac, for tests): what comes back through AppKit's interface, in our words again, and what is asked for through it.
#import "heard_mac.h"

void vui_test_reader(vui_window *w, int32_t on) {
  @autoreleasepool {
    vui_tell_heard(w, on != 0);
    if (!on) vui_deafen(w);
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
    if ([role isEqual:vui_role_words[i].role] && (sub == vui_role_words[i].sub || [sub isEqual:vui_role_words[i].sub])) return heard_role_name(i);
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
  s.keys = utf8(attribute(e, @"AXKeyShortcutsValue"));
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
    if (!NSEqualRanges(r, [all rangeOfComposedCharacterSequenceAtIndex:at])) return "wrong letter";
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
    for (int i = 0; i < VUI_MANY_ACTS; i++) {
      if (vui_acts[i].ask != what || (what == VUI_ASK_SCROLL && vui_acts[i].which != which)) continue;
      if (![[e accessibilityActionNames] containsObject:vui_acts[i].name]) return 0;
      [e accessibilityPerformAction:vui_acts[i].name];
      return 1;
    }
    return 0;
  }
}
