#include "../found.h"
#include <stdio.h>
#include <string.h>

// The kernel's own list of sound devices, a line each; what can record says "capture".
int32_t microphones_found(void) {
  FILE *list = fopen("/proc/asound/pcm", "r");
  char line[512];
  int32_t found = 0;
  if (list == NULL) return 0;
  while (fgets(line, sizeof line, list) != NULL) found += strstr(line, "capture") != NULL;
  fclose(list);
  return found;
}
