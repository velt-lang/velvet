// os.h on every desktop: a window's handle is its window's for good.
#include "os.h"

vgpu_phone *vgpu_os_phone(void *handle) {
  (void)handle;
  return NULL;
}
