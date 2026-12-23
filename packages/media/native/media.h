// The media layer's C API: image files as pixels. Each OS brings its own decoder (native/mac: ImageIO); the rest
// is common.c. Any thread may use it; one job is used by one at a time.
#ifndef VMEDIA_H
#define VMEDIA_H

#include <stdint.h>

// A file on its way to pixels.
typedef struct vmedia_job vmedia_job;

// Whether there is an image, or why not.
enum {
  VMEDIA_FINE = 0,
  VMEDIA_BROKEN = 1,     // it doesn't decode, or ends too early
  VMEDIA_NO_DECODER = 3,  // the system's isn't used here: src/lib.velt decodes itself
  VMEDIA_TOO_LARGE = 2,  // more than `VMEDIA_SIDE` pixels along a side or `VMEDIA_PIXELS` in all
};

enum { VMEDIA_SIDE = 16384, VMEDIA_PIXELS = 1 << 26 };

typedef struct vmedia_info {
  int32_t width;
  int32_t height;
  int32_t state;
} vmedia_info;

// Copies the bytes of a PNG or JPEG file; NULL when there is no memory for them.
vmedia_job *vmedia_begin(const uint8_t *bytes, uint64_t length);
// Decodes it, once. This is what takes long.
void vmedia_run(vmedia_job *job);
// What became of it.
void vmedia_look(const vmedia_job *job, vmedia_info *info);
// Frees it. `into`, unless NULL, has room for `width * height * 4` and gets its pixels: RGBA with the numbers of
// the file, no colour profile applied and the alpha not multiplied in.
void vmedia_end(vmedia_job *job, uint8_t *into);

// The OS's part, for common.c only.
typedef struct vmedia_image vmedia_image;
// NULL, and why in `info`, when it doesn't decode. It asks `vmedia_size` before it takes memory for the pixels.
vmedia_image *vmedia_open(const uint8_t *bytes, uint64_t length, vmedia_info *info);
int32_t vmedia_pixels(vmedia_image *image, uint8_t *into);
void vmedia_close(vmedia_image *image);
// The state of an image that says it is so large, in a file of `length` bytes.
int32_t vmedia_size(int64_t width, int64_t height, uint64_t length);

#endif
