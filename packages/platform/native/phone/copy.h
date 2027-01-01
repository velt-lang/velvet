// The view's own copy of the text that the user types into. The system asks for it at any time, and can't wait for the app: so what is
// typed is in the copy at once, and the app is told. When the app then says what it has (`vui_host_field_now`), that holds.
// C alone, no call of any system: for any view that has no text of its own kind to keep it in, and its tests run on any computer
// (tests/copy.c). Places are UTF-16 units of the whole text. Of a secret field nothing is ever in it: `vui_host_field_now` gives none.
#ifndef COPY_H
#define COPY_H

#include <stdint.h>

typedef struct {
  int64_t from, to;
} span; // from < 0: none

typedef struct {
  uint16_t *units; // what is known of the text
  int64_t count;
  int64_t start;   // where in the whole text that begins
  span selected;
  span composed;   // what isn't settled yet
} copy;

enum { COPY_SAME = 0, COPY_CARET = 1, COPY_TEXT = 2 };
// The app says what it has. `copy_against`: what in it is another than the copy has, which the system must be told of before it holds.
// `copy_told` makes it hold. Another text ends what is composed.
int copy_against(const copy *c, const char *text, int64_t start, int64_t from, int64_t to);
int copy_told(copy *c, const char *text, int64_t start, int64_t from, int64_t to);
void copy_free(copy *c);

// `from` to `to` becomes `text`, with the caret after it. Places outside of what is known are brought to its ends. Gives the span that gave way.
span copy_type(copy *c, const char *text, span at);
// `text` takes the place of what is composed, or else of `at`, or, if that is none, of what is selected; `selected` counts in `text`.
// Gives the span that gave way.
span copy_compose(copy *c, const char *text, span at, span selected);
void copy_settle(copy *c);
void copy_select(copy *c, span at);

int64_t copy_end(const copy *c); // the last place that is known
// A place moved into what is known, and off the middle of a letter of two units.
int64_t copy_place(const copy *c, int64_t at);
// The text of a span, UTF-8 from malloc.
char *copy_text(const copy *c, span at);

#endif
