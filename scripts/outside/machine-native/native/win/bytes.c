#include "../bytes.h"
#include <windows.h>

int64_t machine_about_bytes(void) {
  MEMORYSTATUSEX says = {.dwLength = sizeof says};
  return GlobalMemoryStatusEx(&says) ? (int64_t)says.ullTotalPhys : 0;
}
