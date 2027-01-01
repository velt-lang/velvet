#include "../found.h"
#include <windows.h>
#include <mmsystem.h>

int32_t microphones_found(void) { return (int32_t)waveInGetNumDevs(); }
