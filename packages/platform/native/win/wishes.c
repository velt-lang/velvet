// What the user wants of all programs. Less motion is the setting "Animation effects", turned off.
#include "win.h"

int32_t vui_os_less_motion(void) {
  BOOL animate = TRUE;
  SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animate, 0);
  return !animate;
}

// Not asked yet: light colours, and none of the user's own.
int32_t vui_os_dark(void) { return 0; }
int32_t vui_os_accent(void) { return -1; }
