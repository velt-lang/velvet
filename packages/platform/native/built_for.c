// Which system the program was built for, as each system's own part says it, or as a test plays it. Every platform's.
#include "built_for.h"

#include "vui.h"

static int32_t played;
int32_t vui_built_for(void) { return played ? played : vui_os_built_for(); }
void vui_test_built_for(int32_t as) { played = as; }
