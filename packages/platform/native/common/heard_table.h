// Tables by row and column, from the tree that a screen reader hears (heard_table.c). Of a long one only the rows near what is
// seen are there; they are counted by what the tree says, so a row's number is its own among all.
#ifndef VUI_HEARD_TABLE_H
#define VUI_HEARD_TABLE_H

#include "heard_tree.h"

int table_is(const heard_node *n);
int table_is_cell(const heard_node *n);

typedef struct {
  int64_t id, row_id;
  int32_t row, column; // from 0
} table_cell;
typedef struct {
  table_cell *cells; // from malloc, row by row
  uint32_t many;
  int32_t rows, columns; // of all, also of those without a node
} table_grid;
table_grid table_read(const heard_tree *t, int64_t table);
// NULL: there is none, or none now.
const table_cell *table_at(const table_grid *g, int32_t row, int32_t column);
const table_cell *table_find(const table_grid *g, int64_t id);

#endif
