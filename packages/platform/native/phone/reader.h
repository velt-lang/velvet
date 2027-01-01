// What host.c needs of the screen reader's part (reader.c); what a view asks of it is host.h's.
#ifndef VUI_PHONE_READER_H
#define VUI_PHONE_READER_H

#include "../common/common.h"

// Somebody listens, or nobody any more: the program hears VUI_HEARD when that is another than before.
void vui_reader_listen(vui_window *w, int on);
// In so many seconds the view is to be told of what changed; below 0: nothing is to tell. 0: now.
double vui_reader_due(const vui_window *w);
// Whether it is told now, with this call: then not again until it asked what changed, nor sooner than a fifth of a second after.
int vui_reader_wants(vui_window *w);
// A reader asks something of a node: a VUI_ASK to the program, if the node is read now and can it.
void vui_reader_ask(vui_window *w, int64_t id, int32_t ask, int32_t which, double x, double y, const char *text);

#endif
