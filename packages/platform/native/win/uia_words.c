// Roles and attributes: from what packages/a11y says, which is the web's, to UI Automation's. As browsers do it, by the W3C's
// Core Accessibility API Mappings, so that a reader meets nothing that it doesn't know from there.
#include "uia.h"

#include <stdio.h>
#include <stdlib.h>

static const CONTROLTYPEID types[HEARD_ROLE_COUNT] = {
    [HEARD_ROLE_alert] = UIA_GroupControlTypeId,
    [HEARD_ROLE_alertdialog] = UIA_WindowControlTypeId,
    [HEARD_ROLE_application] = UIA_PaneControlTypeId,
    [HEARD_ROLE_article] = UIA_GroupControlTypeId,
    [HEARD_ROLE_button] = UIA_ButtonControlTypeId,
    [HEARD_ROLE_cell] = UIA_DataItemControlTypeId,
    [HEARD_ROLE_checkbox] = UIA_CheckBoxControlTypeId,
    [HEARD_ROLE_columnheader] = UIA_DataItemControlTypeId,
    [HEARD_ROLE_combobox] = UIA_ComboBoxControlTypeId,
    [HEARD_ROLE_dialog] = UIA_WindowControlTypeId,
    [HEARD_ROLE_document] = UIA_DocumentControlTypeId,
    [HEARD_ROLE_form] = UIA_GroupControlTypeId,
    [HEARD_ROLE_grid] = UIA_DataGridControlTypeId,
    [HEARD_ROLE_gridcell] = UIA_DataItemControlTypeId,
    [HEARD_ROLE_group] = UIA_GroupControlTypeId,
    [HEARD_ROLE_heading] = UIA_TextControlTypeId,
    [HEARD_ROLE_img] = UIA_ImageControlTypeId,
    [HEARD_ROLE_link] = UIA_HyperlinkControlTypeId,
    [HEARD_ROLE_list] = UIA_ListControlTypeId,
    [HEARD_ROLE_listbox] = UIA_ListControlTypeId,
    [HEARD_ROLE_listitem] = UIA_ListItemControlTypeId,
    [HEARD_ROLE_log] = UIA_GroupControlTypeId,
    [HEARD_ROLE_main] = UIA_GroupControlTypeId,
    [HEARD_ROLE_menu] = UIA_MenuControlTypeId,
    [HEARD_ROLE_menubar] = UIA_MenuBarControlTypeId,
    [HEARD_ROLE_menuitem] = UIA_MenuItemControlTypeId,
    [HEARD_ROLE_menuitemcheckbox] = UIA_MenuItemControlTypeId,
    [HEARD_ROLE_menuitemradio] = UIA_MenuItemControlTypeId,
    [HEARD_ROLE_meter] = UIA_ProgressBarControlTypeId,
    [HEARD_ROLE_navigation] = UIA_GroupControlTypeId,
    [HEARD_ROLE_none] = UIA_GroupControlTypeId,
    [HEARD_ROLE_option] = UIA_ListItemControlTypeId,
    [HEARD_ROLE_paragraph] = UIA_GroupControlTypeId,
    [HEARD_ROLE_progressbar] = UIA_ProgressBarControlTypeId,
    [HEARD_ROLE_radio] = UIA_RadioButtonControlTypeId,
    [HEARD_ROLE_radiogroup] = UIA_ListControlTypeId,
    [HEARD_ROLE_region] = UIA_GroupControlTypeId,
    [HEARD_ROLE_row] = UIA_DataItemControlTypeId,
    [HEARD_ROLE_rowgroup] = UIA_GroupControlTypeId,
    [HEARD_ROLE_rowheader] = UIA_DataItemControlTypeId,
    [HEARD_ROLE_scrollbar] = UIA_ScrollBarControlTypeId,
    [HEARD_ROLE_search] = UIA_GroupControlTypeId,
    [HEARD_ROLE_searchbox] = UIA_EditControlTypeId,
    [HEARD_ROLE_separator] = UIA_SeparatorControlTypeId,
    [HEARD_ROLE_slider] = UIA_SliderControlTypeId,
    [HEARD_ROLE_spinbutton] = UIA_SpinnerControlTypeId,
    [HEARD_ROLE_status] = UIA_GroupControlTypeId,
    [HEARD_ROLE_switch] = UIA_ButtonControlTypeId,
    [HEARD_ROLE_tab] = UIA_TabItemControlTypeId,
    [HEARD_ROLE_table] = UIA_TableControlTypeId,
    [HEARD_ROLE_tablist] = UIA_TabControlTypeId,
    [HEARD_ROLE_tabpanel] = UIA_PaneControlTypeId,
    [HEARD_ROLE_text] = UIA_TextControlTypeId,
    [HEARD_ROLE_textbox] = UIA_EditControlTypeId,
    [HEARD_ROLE_timer] = UIA_PaneControlTypeId,
    [HEARD_ROLE_toolbar] = UIA_ToolBarControlTypeId,
    [HEARD_ROLE_tooltip] = UIA_ToolTipControlTypeId,
    [HEARD_ROLE_tree] = UIA_TreeControlTypeId,
    [HEARD_ROLE_treegrid] = UIA_DataGridControlTypeId,
    [HEARD_ROLE_treeitem] = UIA_TreeItemControlTypeId,
    [HEARD_ROLE_window] = UIA_WindowControlTypeId,
};
CONTROLTYPEID uia_type(const heard_node *n) { return types[n->role]; }

LANDMARKTYPEID uia_landmark(const heard_node *n) {
  switch (n->role) {
    case HEARD_ROLE_form: return UIA_FormLandmarkTypeId;
    case HEARD_ROLE_main: return UIA_MainLandmarkTypeId;
    case HEARD_ROLE_navigation: return UIA_NavigationLandmarkTypeId;
    case HEARD_ROLE_search: return UIA_SearchLandmarkTypeId;
    case HEARD_ROLE_region: return UIA_CustomLandmarkTypeId;
    default: return 0;
  }
}

static void add(heard_words *out, const char *name, const char *value) {
  if (out->length) heard_write(out, ";");
  heard_write(out, name);
  heard_write(out, "=");
  heard_write(out, value);
}
static void add_number(heard_words *out, const char *name, double v) {
  char words[32];
  snprintf(words, sizeof words, "%.15g", v);
  add(out, name, words);
}
// (Names of several words would need a space, which parts one combination from the next.)
static const heard_key_word key_words[] = {
    {"Control", "Ctrl"},   {"Meta", "Windows"}, {"Escape", "Esc"},     {"ArrowLeft", "Left"},
    {"ArrowRight", "Right"}, {"ArrowUp", "Up"},   {"ArrowDown", "Down"}, {NULL, NULL}};
char *uia_keys(const heard_node *n) {
  uint32_t bytes;
  return heard_keys(heard_text(n, HEARD_KEYS, &bytes), key_words, 0);
}
char *uia_keys_back(const char *keys) { return heard_keys(keys, key_words, 1); }

char *uia_attributes(const heard_node *n) {
  heard_words out = {0};
  heard_write(&out, "");
  const char *popup = heard_popup_word(HEARD_STATE(n, POPUP));
  const char *min = heard_part(n, HEARD_MIN), *max = heard_part(n, HEARD_MAX), *count = heard_part(n, HEARD_COUNT);
  if (popup) add(&out, "haspopup", popup);
  if (HEARD_STATE(n, SORTED)) add(&out, "sort", HEARD_STATE(n, SORTED) == 1 ? "ascending" : "descending");
  if (HEARD_STATE(n, BUSY)) add(&out, "busy", "true");
  if (HEARD_STATE(n, MODAL)) add(&out, "modal", "true");
  if (HEARD_STATE(n, MULTILINE)) add(&out, "multiline", "true");
  if (HEARD_STATE(n, MULTIPLE)) add(&out, "multiselectable", "true");
  if (HEARD_STATE(n, READ_ONLY)) add(&out, "readonly", "true");
  // Whether there is a limit: RangeValue always has numbers for both.
  if (min) add_number(&out, "valuemin", *(const double *)(const void *)min);
  if (max) add_number(&out, "valuemax", *(const double *)(const void *)max);
  if (count) {
    int table = n->role == HEARD_ROLE_table || n->role == HEARD_ROLE_grid || n->role == HEARD_ROLE_treegrid;
    add_number(&out, table ? "rowcount" : n->role == HEARD_ROLE_row ? "colcount" : "setsize",
               *(const int32_t *)(const void *)count);
  }
  return out.text;
}

BSTR uia_text(const char *text) {
  int n = MultiByteToWideChar(CP_UTF8, 0, text, -1, NULL, 0);
  BSTR s = SysAllocStringLen(NULL, n > 0 ? (UINT)n - 1 : 0);
  if (s && n > 0) MultiByteToWideChar(CP_UTF8, 0, text, -1, s, n);
  return s;
}
