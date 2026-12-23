// media.h for every OS: what doesn't depend on the decoder.
#include "media.h"

int32_t vmedia_size(int64_t width, int64_t height) {
  if (width <= 0 || height <= 0) return VMEDIA_BROKEN;
  return width > VMEDIA_SIDE || height > VMEDIA_SIDE ? VMEDIA_TOO_LARGE : VMEDIA_FINE;
}
