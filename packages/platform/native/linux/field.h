// A text counted in characters, as AT-SPI does, and what of it changed (field.c). The tree counts in UTF-16.
#ifndef VUI_FIELD_H
#define VUI_FIELD_H

// All texts are UTF-8. A place beyond the end counts as the end, one before the beginning as that.
long field_count(const char *text);
long field_from_units(const char *text, long units); // one in the middle of a character gives the character
long field_to_units(const char *text, long at);
int field_character(const char *text, long at); // its number in Unicode; 0: there is none
char *field_part(const char *text, long from, long to); // from malloc

// At `at`, so many characters went and so many came.
typedef struct {
  long at, removed, added;
} field_change;
// `caret`: where it is now, or -1. It tells which of several equal letters came or went.
field_change field_changed(const char *was, const char *is, long caret);
// `text` with `with` in place of `from` to `to`, from malloc.
char *field_replaced(const char *text, long from, long to, const char *with);

#endif
