// atspi.c's, for atspi_test.c beside it.
#ifndef VUI_ATSPI_H
#define VUI_ATSPI_H

#include "../common/heard_tree.h"
#include "bus.h"
#include "linux.h"

void atspi_only_tests(void);
char *atspi_notices(void); // `vui_test_notices`: what was told since the last call, from malloc         // no window is told but by `atspi_listen`, and no real reader is looked for
void atspi_listen(vui_window *w, int on);
const char *atspi_act_name(int32_t ask, int32_t which); // of an action; NULL: it has none of ours
int atspi_act_is_ours(const char *name);                // or else one of the app's own `actions`

#endif
