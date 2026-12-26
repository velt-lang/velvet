// A source, held for whoever reads from it (sound.h, `vsnd_bytes_…`).
#include <stdlib.h>

#include "../sound.h"

struct vsnd_bytes {
  vsnd_source from;
};

vsnd_bytes *vsnd_bytes_open(const vsnd_source *from) {
  vsnd_bytes *b = malloc(sizeof *b);
  if (b) {
    b->from = *from;
  } else {
    from->close(from->of);
  }
  return b;
}
int64_t vsnd_bytes_size(vsnd_bytes *b) { return b->from.size(b->from.of); }
int64_t vsnd_bytes_read(vsnd_bytes *b, int64_t at, uint8_t *into, int64_t count) {
  return b->from.read(b->from.of, at, into, count);
}
void vsnd_bytes_close(vsnd_bytes *b) {
  b->from.close(b->from.of);
  free(b);
}
