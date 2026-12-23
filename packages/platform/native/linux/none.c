// What isn't there yet (epic E14): the desktop's settings.
#include "linux.h"

// The desktop's settings (the portal's) aren't asked yet.
int32_t vui_os_less_motion(void) { return 0; }

// Neither window system counts them.
int64_t vui_test_clipboard_changes(void) { return 0; }
