// sound, for the browser's mixer: what our C and dr_libs need of <string.h>.
#ifndef VSND_WEB_STRING_H
#define VSND_WEB_STRING_H
#include <stddef.h>
void *memcpy(void *to, const void *from, size_t count);
void *memmove(void *to, const void *from, size_t count);
void *memset(void *to, int value, size_t count);
int memcmp(const void *a, const void *b, size_t count);
#endif
