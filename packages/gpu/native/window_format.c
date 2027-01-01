// The pixels of a window: the system's word, or what a test plays in its place.
#include "gpu.h"
#include "os.h"

static int32_t played; // 0: nothing

int32_t vgpu_window_format(void) { return played ? played : vgpu_os_window_format(); }
void vgpu_test_window_format(int32_t format) { played = format; }
