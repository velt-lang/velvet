// Tables by row and column (heard_table.h).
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
  for (uint32_t i = 0; i < g->many; i++) {
    if (g->cells[i].row == row && g->cells[i].column == column) return &g->cells[i];
  }
  return NULL;
}
const table_cell *table_find(const table_grid *g, int64_t id) {
  for (uint32_t i = 0; i < g->many; i++) {
    if (g->cells[i].id == id) return &g->cells[i];
  }
  return NULL;
}
