// sound, for the browser's mixer: what our C and dr_libs need of <stdlib.h>.
#ifndef VSND_WEB_STDLIB_H
#define VSND_WEB_STDLIB_H
#include <stddef.h>
void *malloc(size_t count);
void *calloc(size_t count, size_t each);
void *realloc(void *at, size_t count);
void free(void *at);
_Noreturn void abort(void);
#endif
