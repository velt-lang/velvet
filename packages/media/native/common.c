// media.h for every OS: a file's way to pixels, without the decoder itself.
#include "media.h"

#include <stdlib.h>
#include <string.h>

struct vmedia_job {
  uint8_t *bytes;
  uint64_t length;
  uint8_t *pixels;
  vmedia_info info;
};

vmedia_job *vmedia_begin(const uint8_t *bytes, uint64_t length) {
  vmedia_job *j = calloc(1, sizeof *j);
  uint8_t *copy = malloc(length ? length : 1);
  if (!j || !copy) {
    free(j);
    free(copy);
    return NULL;
  }
  memcpy(copy, bytes, length);
  j->bytes = copy;
  j->length = length;
  j->info.state = VMEDIA_BROKEN;
  return j;
}

void vmedia_run(vmedia_job *j) {
  vmedia_image *image = vmedia_open(j->bytes, j->length, &j->info);
  if (!image) return;
  // (`vmedia_size` has looked at them: the product is no more than VMEDIA_PIXELS.)
  j->pixels = malloc((size_t)j->info.width * (size_t)j->info.height * 4);
  if (!j->pixels || !vmedia_pixels(image, j->pixels)) j->info.state = VMEDIA_BROKEN;
  vmedia_close(image);
}

void vmedia_look(const vmedia_job *j, vmedia_info *info) { *info = j->info; }

void vmedia_end(vmedia_job *j, uint8_t *into) {
  if (into && j->pixels && j->info.state == VMEDIA_FINE) {
    memcpy(into, j->pixels, (size_t)j->info.width * (size_t)j->info.height * 4);
  }
  free(j->pixels);
  free(j->bytes);
  free(j);
}

int32_t vmedia_size(int64_t width, int64_t height, uint64_t length) {
  if (width <= 0 || height <= 0) return VMEDIA_BROKEN;
  if (width > VMEDIA_SIDE || height > VMEDIA_SIDE || width * height > VMEDIA_PIXELS) return VMEDIA_TOO_LARGE;
  // No file packs more into a byte (deflate at its best, one bit a pixel): it lies about its size.
  return (uint64_t)(width * height) > length * 8300 ? VMEDIA_BROKEN : VMEDIA_FINE;
}
