// media.h on Windows: not yet (epic E13, task 5: Windows Imaging Component). No image opens.
#include <stddef.h>

#include "../media.h"

vmedia_image *vmedia_open(const uint8_t *bytes, uint64_t length, vmedia_info *info) {
  (void)bytes, (void)length;
  *info = (vmedia_info){.state = VMEDIA_NO_DECODER};
  return NULL;
}
int32_t vmedia_pixels(vmedia_image *image, uint8_t *into) {
  (void)image, (void)into;
  return 0;
}
void vmedia_close(vmedia_image *image) { (void)image; }
