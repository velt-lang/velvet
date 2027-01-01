#include "../bytes.h"
#include <sys/sysctl.h>
#include <sys/types.h>

int64_t machine_about_bytes(void) {
  int64_t bytes = 0;
  size_t size = sizeof bytes;
  return sysctlbyname("hw.memsize", &bytes, &size, NULL, 0) == 0 ? bytes : 0;
}
