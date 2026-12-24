// Tables by row and column, and what is selected in a list or a table (heard_table.h).
#include "heard_table.h"

#include <stdlib.h>

enum { DEEP = 16 }; // so many nodes lie between a table and its rows at most; a tree with a loop in it comes to an end

int table_is(const heard_node *n) {
  return n->role == HEARD_ROLE_table || n->role == HEARD_ROLE_grid || n->role == HEARD_ROLE_treegrid;
}
int table_is_cell(const heard_node *n) {
  return n->role == HEARD_ROLE_cell || n->role == HEARD_ROLE_gridcell || n->role == HEARD_ROLE_columnheader ||
         n->role == HEARD_ROLE_rowheader;
}
int table_is_chooser(const heard_node *n) {
  return table_is(n) || n->role == HEARD_ROLE_listbox || n->role == HEARD_ROLE_tablist || n->role == HEARD_ROLE_tree;
}

static int32_t number(const heard_node *n, uint32_t part, int32_t otherwise) {
  const char *at = heard_part(n, part);
  return at ? *(const int32_t *)(const void *)at : otherwise;
}
static int32_t larger(int32_t a, int32_t b) { return a > b ? a : b; }

static void read_row(const heard_tree *t, int64_t row, table_grid *g, int32_t at) {
  const heard_node *n = heard_get(t, row);
  uint32_t many;
  const int64_t *in = heard_list(n, HEARD_CHILDREN, &many);
  int32_t column = 0;
  g->cells = realloc(g->cells, (g->many + many + 1) * sizeof *g->cells);
  if (!g->cells) abort();
  for (uint32_t i = 0; i < many; i++) {
    const heard_node *c = heard_get(t, in[i]);
    if (!c || !table_is_cell(c)) continue;
    column = number(c, HEARD_INDEX, column);
    g->cells[g->many++] = (table_cell){.id = in[i], .row_id = row, .row = at, .column = column++};
  }
  g->columns = larger(g->columns, larger(column, number(n, HEARD_COUNT, 0)));
}
// `next`: the number of the next row that says none itself.
static void read_rows(const heard_tree *t, int64_t id, table_grid *g, int32_t *next, int depth) {
  uint32_t many;
  const int64_t *in = heard_list(heard_get(t, id), HEARD_CHILDREN, &many);
  for (uint32_t i = 0; i < many && depth < DEEP; i++) {
    const heard_node *c = heard_get(t, in[i]);
    if (!c || table_is(c) || table_is_cell(c)) continue;
    if (c->role != HEARD_ROLE_row) {
      read_rows(t, in[i], g, next, depth + 1);
      continue;
    }
    int32_t row = number(c, HEARD_INDEX, *next);
    read_row(t, in[i], g, row);
    *next = row + 1;
    g->rows = larger(g->rows, *next);
  }
}
table_grid table_read(const heard_tree *t, int64_t table) {
  table_grid g = {0};
  int32_t next = 0;
  const heard_node *n = heard_get(t, table);
  if (!n) return g;
  g.rows = number(n, HEARD_COUNT, 0);
  read_rows(t, table, &g, &next, 0);
  return g;
}
const table_cell *table_at(const table_grid *g, int32_t row, int32_t column) {
  for (uint32_t i = 0; i < g->many; i++) if (g->cells[i].row == row && g->cells[i].column == column) return &g->cells[i];
  return NULL;
}
const table_cell *table_find(const table_grid *g, int64_t id) {
  for (uint32_t i = 0; i < g->many; i++) if (g->cells[i].id == id) return &g->cells[i];
  return NULL;
}

static int64_t around(const heard_tree *t, int64_t id, int (*is)(const heard_node *n)) {
  size_t left = heard_size(t);
  for (id = heard_parent(t, id); id && left--; id = heard_parent(t, id)) {
    const heard_node *n = heard_get(t, id);
    if (!n) return 0;
    if (is(n)) return id;
  }
  return 0;
}
int64_t table_around(const heard_tree *t, int64_t cell) { return around(t, cell, table_is); }
int64_t table_chooser(const heard_tree *t, int64_t id) { return around(t, id, table_is_chooser); }

static int is_item(const heard_node *n) { return n->role == HEARD_ROLE_treeitem; }
static int is_tree(const heard_node *n) { return n->role == HEARD_ROLE_tree; }
// The item one level above `level` that is nearest before `id`, or around it.
static int64_t above(const heard_tree *t, int64_t id, int32_t level) {
  uint32_t many, i = 0;
  const int64_t *in = heard_list(heard_get(t, heard_parent(t, id)), HEARD_CHILDREN, &many);
  while (i < many && in[i] != id) i++;
  while (i-- > 0) {
    const heard_node *n = heard_get(t, in[i]);
    int32_t is = n && is_item(n) ? number(n, HEARD_LEVEL, 0) : level;
    if (is < level) return is == level - 1 ? in[i] : 0;
  }
  int64_t outer = around(t, id, is_item);
  return outer && number(heard_get(t, outer), HEARD_LEVEL, 0) == level - 1 ? outer : 0;
}
int64_t table_tree_parent(const heard_tree *t, int64_t item) {
  const heard_node *n = heard_get(t, item);
  int32_t level = n && is_item(n) ? number(n, HEARD_LEVEL, 0) : 0;
  if (level < 1) return 0;
  int64_t tree = around(t, item, is_tree), first = level == 1 ? tree : above(t, item, level), up = first;
  while (up && level > 2) up = above(t, up, --level);
  return tree && up ? first : 0;
}

static void add_selected(const heard_tree *t, int64_t id, int64_t *all, uint32_t *many, size_t *left) {
  uint32_t count;
  const int64_t *in = heard_list(heard_get(t, id), HEARD_CHILDREN, &count);
  for (uint32_t i = 0; i < count && *left; i++) {
    const heard_node *c = heard_get(t, in[i]);
    if (!c) continue;
    --*left;
    if (HEARD_STATE(c, SELECTED) == 2) all[(*many)++] = in[i];
    else if (!table_is_chooser(c)) add_selected(t, in[i], all, many, left);
  }
}
int64_t *table_selected(const heard_tree *t, int64_t id, uint32_t *many) {
  size_t left = heard_size(t);
  int64_t *all = malloc((left + 1) * sizeof *all);
  if (!all) abort();
  *many = 0;
  add_selected(t, id, all, many, &left);
  return all;
}
