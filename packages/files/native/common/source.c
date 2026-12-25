// A file, or a part of one, for the C of another package (files.h).
#include "../files.h"

#include <stdlib.h>

typedef struct part {
  vfiles_file *file;
  int64_t from, length;
} part;

// What is there: a part that says it is longer than its file isn't believed, as what is read of it is counted by this.
static int64_t size_of(void *of) {
  const part *p = of;
  const int64_t size = vfiles_size(p->file);
  if (size < 0) {
    return -1;
  }
  const int64_t left = size > p->from ? size - p->from : 0;
  return p->length >= 0 && p->length < left ? p->length : left;
}
static int64_t read_of(void *of, int64_t at, uint8_t *into, int64_t count) {
  const part *p = of;
  if (at < 0) {
    return -1;
  }
  if (p->length >= 0) {
    const int64_t left = at < p->length ? p->length - at : 0;
    count = count < left ? count : left;
  }
  return vfiles_read(p->file, p->from + at, into, count);
}
static void close_of(void *of) {
  vfiles_close(((part *)of)->file);
  free(of);
}

vfiles_source *vfiles_source_open(const char *path, int64_t from, int64_t length) {
  vfiles_source *source = malloc(sizeof *source);
  part *p = malloc(sizeof *p);
  vfiles_file *file = source && p && from >= 0 ? vfiles_open(path, NULL) : NULL;
  if (!file) {
    free(source);
    free(p);
    return NULL;
  }
  *p = (part){file, from, length};
  *source = (vfiles_source){p, size_of, read_of, close_of};
  return source;
}
void vfiles_source_free(vfiles_source *source) { free(source); }
