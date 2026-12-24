// Tables by row and column, and what is selected in a list or a table, from the tree (heard_table.c). Of a long one only the rows
// near what is seen are there; they are counted by what the tree says, so a row's number is its own among all.
#ifndef VUI_HEARD_TABLE_H
#define VUI_HEARD_TABLE_H

#include "heard_tree.h"

int table_is(const heard_node *n);
int table_is_cell(const heard_node *n);
int table_is_chooser(const heard_node *n); // something of it can be selected: a list, tabs, a tree, a table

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

// The table that a cell is in; 0: none.
int64_t table_around(const heard_tree *t, int64_t cell);
// The nearest around it of which something can be selected; 0: none.
int64_t table_chooser(const heard_tree *t, int64_t id);
// What a tree's item is under: the item before it that is one level up, or the tree itself. 0: it says no level, or one of
// those above it isn't there now, by which its level would be counted wrong.
int64_t table_tree_parent(const heard_tree *t, int64_t item);
// Those in it that are selected, from malloc. What is in a table within it is that one's.
int64_t *table_selected(const heard_tree *t, int64_t id, uint32_t *many);

#endif
