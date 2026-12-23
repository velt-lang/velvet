// What the user wants of all programs. Less motion is the setting "Animation effects", turned off.
#include "win.h"

int32_t vui_os_less_motion(void) {
  BOOL animate = TRUE;
  SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &animate, 0);
  return !animate;
}
