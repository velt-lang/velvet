// What the system asks of a field and can't wait for: a draft of what host.h says is to come with the input of text.
#ifndef FIELD_H
#define FIELD_H

#include <stdint.h>

// The field with the focus, as the last turn left it. Good until the next call of the host. NULL: none has it.
typedef struct {
  const char *text;
  int64_t start;              // where in the whole text `text` begins
  int64_t from, to;           // selected
  double x, y, width, height; // the caret
  int32_t kind, flags;        // a VUI_KIND_…, VUI_FIELD_… as bits
} vui_host_field;
const vui_host_field *vui_host_field_now(int32_t window);

#endif
