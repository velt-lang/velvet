// What this system doesn't tell.
#include "linux.h"

// Neither window system counts the clipboard's changes.
int64_t vui_test_clipboard_changes(void) { return 0; }
