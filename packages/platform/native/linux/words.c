// Roles, states and attributes: from what packages/a11y says, which is the web's, to AT-SPI's. As browsers do it, by the
// W3C's Core Accessibility API Mappings, so that a reader meets nothing that it doesn't know from there.
#include "words.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const uint8_t roles[HEARD_ROLE_COUNT] = {
    [HEARD_ROLE_alert] = 101, // notification
    [HEARD_ROLE_alertdialog] = 2, // alert
    [HEARD_ROLE_application] = 78, // embedded
    [HEARD_ROLE_article] = 109, // article
    [HEARD_ROLE_button] = 43, // push button
    [HEARD_ROLE_cell] = 56, // table cell
    [HEARD_ROLE_checkbox] = 7, // check box
    [HEARD_ROLE_columnheader] = 57, // table column header
    [HEARD_ROLE_combobox] = 11, // combo box
    [HEARD_ROLE_dialog] = 16, // dialog
    [HEARD_ROLE_document] = 82, // document frame
    [HEARD_ROLE_form] = 110, // landmark
    [HEARD_ROLE_grid] = 55, // table
    [HEARD_ROLE_gridcell] = 56, // table cell
    [HEARD_ROLE_group] = 39, // panel
    [HEARD_ROLE_heading] = 83, // heading
    [HEARD_ROLE_img] = 27, // image
    [HEARD_ROLE_link] = 88, // link
    [HEARD_ROLE_list] = 31, // list
    [HEARD_ROLE_listbox] = 98, // list box
    [HEARD_ROLE_listitem] = 32, // list item
    [HEARD_ROLE_log] = 111, // log
    [HEARD_ROLE_main] = 110, // landmark
    [HEARD_ROLE_menu] = 33, // menu
    [HEARD_ROLE_menubar] = 34, // menu bar
    [HEARD_ROLE_menuitem] = 35, // menu item
    [HEARD_ROLE_menuitemcheckbox] = 8, // check menu item
    [HEARD_ROLE_menuitemradio] = 45, // radio menu item
    [HEARD_ROLE_meter] = 103, // level bar
    [HEARD_ROLE_navigation] = 110, // landmark
    [HEARD_ROLE_none] = 39, // panel
    [HEARD_ROLE_option] = 32, // list item
    [HEARD_ROLE_paragraph] = 73, // paragraph
    [HEARD_ROLE_progressbar] = 42, // progress bar
    [HEARD_ROLE_radio] = 44, // radio button
    [HEARD_ROLE_radiogroup] = 99, // grouping
    [HEARD_ROLE_region] = 110, // landmark
    [HEARD_ROLE_row] = 90, // table row
    [HEARD_ROLE_rowgroup] = 39, // panel
    [HEARD_ROLE_rowheader] = 58, // table row header
    [HEARD_ROLE_scrollbar] = 48, // scroll bar
    [HEARD_ROLE_search] = 110, // landmark
    [HEARD_ROLE_searchbox] = 79, // entry
    [HEARD_ROLE_separator] = 50, // separator
    [HEARD_ROLE_slider] = 51, // slider
    [HEARD_ROLE_spinbutton] = 52, // spin button
    [HEARD_ROLE_status] = 54, // status bar
    [HEARD_ROLE_switch] = 62, // toggle button
    [HEARD_ROLE_tab] = 37, // page tab
    [HEARD_ROLE_table] = 55, // table
    [HEARD_ROLE_tablist] = 38, // page tab list
    [HEARD_ROLE_tabpanel] = 39, // panel
    [HEARD_ROLE_text] = 29, // label
    [HEARD_ROLE_textbox] = 79, // entry
    [HEARD_ROLE_timer] = 115, // timer
    [HEARD_ROLE_toolbar] = 63, // tool bar
    [HEARD_ROLE_tooltip] = 64, // tool tip
    [HEARD_ROLE_tree] = 65, // tree
    [HEARD_ROLE_treegrid] = 66, // tree table
    [HEARD_ROLE_treeitem] = 91, // tree item
    [HEARD_ROLE_window] = 23, // frame
};
uint32_t words_role(const heard_node *n) {
  uint32_t role = roles[n->role];
  if (n->role == HEARD_ROLE_textbox && HEARD_STATE(n, SECRET)) return ROLE_PASSWORD_TEXT;
  // One that is pressed or not, as ARIA's aria-pressed.
  if (n->role == HEARD_ROLE_button && HEARD_STATE(n, CHECKED)) return ROLE_TOGGLE_BUTTON;
  if (role == ROLE_PUSH_BUTTON && HEARD_STATE(n, POPUP) == 1) return ROLE_PUSH_BUTTON_MENU;
  return role;
}
const char *words_role_name(uint32_t role) {
  switch (role) {
#define NAME(number, name) case number: return name;
#define NAMES(X) \
  X(2, "alert") \
  X(7, "check box") \
  X(8, "check menu item") \
  X(11, "combo box") \
  X(16, "dialog") \
  X(23, "frame") \
  X(27, "image") \
  X(29, "label") \
  X(31, "list") \
  X(32, "list item") \
  X(33, "menu") \
  X(34, "menu bar") \
  X(35, "menu item") \
  X(37, "page tab") \
  X(38, "page tab list") \
  X(39, "panel") \
  X(40, "password text") \
  X(42, "progress bar") \
  X(43, "push button") \
  X(44, "radio button") \
  X(45, "radio menu item") \
  X(48, "scroll bar") \
  X(50, "separator") \
  X(51, "slider") \
  X(52, "spin button") \
  X(54, "status bar") \
  X(55, "table") \
  X(56, "table cell") \
  X(57, "table column header") \
  X(58, "table row header") \
  X(62, "toggle button") \
  X(63, "tool bar") \
  X(64, "tool tip") \
  X(65, "tree") \
  X(66, "tree table") \
  X(73, "paragraph") \
  X(75, "application") \
  X(78, "embedded") \
  X(79, "entry") \
  X(82, "document frame") \
  X(83, "heading") \
  X(88, "link") \
  X(90, "table row") \
  X(91, "tree item") \
  X(98, "list box") \
  X(99, "grouping") \
  X(101, "notification") \
  X(103, "level bar") \
  X(109, "article") \
  X(110, "landmark") \
  X(111, "log") \
  X(115, "timer") \
  X(129, "push button menu")
    NAMES(NAME)
    default: return "unknown";
  }
}

states words_states(const heard_node *n) {
  states s = 0;
#define ADD(name) (s |= 1ull << STATE_##name)
  if (!HEARD_STATE(n, DISABLED)) ADD(ENABLED), ADD(SENSITIVE);
  int checked = HEARD_STATE(n, CHECKED), expanded = HEARD_STATE(n, EXPANDED), selected = HEARD_STATE(n, SELECTED);
  if (n->role == HEARD_ROLE_button) {
    if (checked == 2) ADD(PRESSED);
  } else {
    if (checked) ADD(CHECKABLE);
    if (checked == 2) ADD(CHECKED);
  }
  if (checked == 3) ADD(INDETERMINATE);
  if (expanded) ADD(EXPANDABLE);
  if (expanded == 1) ADD(COLLAPSED);
  if (expanded == 2) ADD(EXPANDED);
  if (selected) ADD(SELECTABLE);
  if (selected == 2) ADD(SELECTED);
  if (HEARD_STATE(n, BUSY)) ADD(BUSY);
  if (HEARD_STATE(n, INVALID)) ADD(INVALID_ENTRY);
  if (HEARD_STATE(n, REQUIRED)) ADD(REQUIRED);
  if (HEARD_STATE(n, READ_ONLY)) ADD(READ_ONLY);
  if (HEARD_STATE(n, MODAL)) ADD(MODAL);
  if (HEARD_STATE(n, MULTIPLE)) ADD(MULTISELECTABLE);
  if (HEARD_STATE(n, POPUP)) ADD(HAS_POPUP);
  if (HEARD_STATE(n, TURNED) == 1) ADD(HORIZONTAL);
  if (HEARD_STATE(n, TURNED) == 2) ADD(VERTICAL);
  if (n->can & HEARD_CAN_FOCUS) ADD(FOCUSABLE);
  if (n->can & HEARD_CAN_SET_TEXT) ADD(EDITABLE);
  if (n->can & HEARD_CAN_SELECT) ADD(SELECTABLE_TEXT);
  if (n->role == HEARD_ROLE_textbox || n->role == HEARD_ROLE_searchbox) {
    if (HEARD_STATE(n, MULTILINE)) ADD(MULTI_LINE);
    else ADD(SINGLE_LINE);
  }
#undef ADD
  return s;
}
const char *words_state_name(int state) {
  static const char *const names[STATES] = {
      [STATE_ACTIVE] = "active", [STATE_BUSY] = "busy", [STATE_CHECKED] = "checked", [STATE_COLLAPSED] = "collapsed",
      [STATE_DEFUNCT] = "defunct", [STATE_EDITABLE] = "editable", [STATE_ENABLED] = "enabled",
      [STATE_EXPANDABLE] = "expandable", [STATE_EXPANDED] = "expanded", [STATE_FOCUSABLE] = "focusable",
      [STATE_FOCUSED] = "focused", [STATE_HORIZONTAL] = "horizontal", [STATE_MODAL] = "modal",
      [STATE_MULTI_LINE] = "multi-line", [STATE_MULTISELECTABLE] = "multiselectable", [STATE_PRESSED] = "pressed",
      [STATE_SELECTABLE] = "selectable",
      [STATE_SELECTED] = "selected", [STATE_SENSITIVE] = "sensitive", [STATE_SHOWING] = "showing",
      [STATE_SINGLE_LINE] = "single-line", [STATE_VERTICAL] = "vertical", [STATE_VISIBLE] = "visible",
      [STATE_INDETERMINATE] = "indeterminate", [STATE_REQUIRED] = "required", [STATE_INVALID_ENTRY] = "invalid-entry",
      [STATE_SELECTABLE_TEXT] = "selectable-text",
      [STATE_CHECKABLE] = "checkable", [STATE_HAS_POPUP] = "has-popup", [STATE_READ_ONLY] = "read-only"};
  return state >= 0 && state < STATES ? names[state] : NULL;
}

static const char *const heard_roles[] = {
#define NAME_OF(name) #name,
    HEARD_ROLES(NAME_OF)};

// As a person reads them: Orca says them as they stand, "Page_Up" as "Page up".
static const heard_key_word key_words[] = {
    {"Control", "Ctrl"}, {"Meta", "Super"}, {"Escape", "Esc"}, {"ArrowLeft", "Left"}, {"ArrowRight", "Right"},
    {"ArrowUp", "Up"}, {"ArrowDown", "Down"}, {"PageUp", "Page_Up"}, {"PageDown", "Page_Down"}, {NULL, NULL}};
// A semicolon parts the three pieces, so a key that is one goes by GTK's name, in GTK's way of writing.
static const heard_key_word gtk_words[] = {
    {"Control", "<Control>"}, {"Alt", "<Alt>"}, {"Shift", "<Shift>"}, {"Meta", "<Super>"}, {";", "semicolon"},
    {NULL, NULL}};
char *words_keys(const heard_node *n) {
  uint32_t bytes;
  char *keys = heard_keys(heard_text(n, HEARD_KEYS, &bytes), key_words, 0);
  if (keys && strchr(keys, ';')) {
    free(keys);
    keys = heard_keys(heard_text(n, HEARD_KEYS, &bytes), gtk_words, 0);
    // The first of several, without the pluses: "<Control>semicolon".
    char *to = keys;
    for (const char *from = keys; *from && *from != ' '; from++) if (*from != '+') *to++ = *from;
    *to = 0;
  }
  char *all = malloc(keys ? strlen(keys) + 3 : 1);
  if (!all) abort();
  if (keys) strcat(strcpy(all, ";;"), keys);
  else *all = 0;
  free(keys);
  return all;
}

void words_attributes(const heard_node *n, void (*tell)(void *context, const char *name, const char *value),
                      void *context) {
  char number[32];
  uint32_t bytes;
  // The role itself: what AT-SPI has one word for is still told apart, a search from a form, a switch from a button.
  tell(context, "xml-roles", heard_roles[n->role]);
  const char *at = heard_part(n, HEARD_LEVEL);
  if (at) snprintf(number, sizeof number, "%d", *(const int32_t *)(const void *)at), tell(context, "level", number);
  // Which of how many: `posinset` counts from 1. How many is said by the one they are in, as only that knows.
  at = heard_part(n, HEARD_INDEX);
  if (at) snprintf(number, sizeof number, "%d", *(const int32_t *)(const void *)at + 1), tell(context, "posinset", number);
  at = heard_part(n, HEARD_COUNT);
  if (at) {
    snprintf(number, sizeof number, "%d", *(const int32_t *)(const void *)at);
    tell(context, "child-item-count", number);
  }
  const char *text = heard_text(n, HEARD_VALUE_TEXT, &bytes);
  if (bytes) tell(context, "valuetext", text);
  text = heard_text(n, HEARD_KEYS, &bytes);
  if (bytes) tell(context, "keyshortcuts", text); // as the W3C's mappings have it
  text = heard_text(n, HEARD_PLACEHOLDER, &bytes);
  if (bytes) tell(context, "placeholder-text", text);
  static const char *const popups[] = {NULL, "menu", "listbox", "dialog", "tree", "grid"};
  static const char *const lives[] = {NULL, "polite", "assertive"}, *const sorts[] = {NULL, "ascending", "descending"};
  // AT-SPI's Value gives 0 for a limit that isn't said.
  static const struct { uint32_t part; const char *name; } limits[] = {{HEARD_MIN, "valuemin"}, {HEARD_MAX, "valuemax"}};
  for (int i = 0; i < 2; i++) {
    if (!(at = heard_part(n, limits[i].part))) continue;
    snprintf(number, sizeof number, "%.15g", *(const double *)(const void *)at);
    tell(context, limits[i].name, number);
  }
  uint32_t popup = HEARD_STATE(n, POPUP), live = HEARD_STATE(n, LIVE), sorted = HEARD_STATE(n, SORTED);
  if (popup && popup < 6) tell(context, "haspopup", popups[popup]);
  if (live && live < 3) tell(context, "live", lives[live]);
  if (sorted && sorted < 3) tell(context, "sort", sorts[sorted]);
}
