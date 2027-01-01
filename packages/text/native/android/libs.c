// The libraries of ../linux/libs.h on Android: an app may not open the system's own, so FreeType and HarfBuzz are linked into it, and
// what includes libs.h is compiled with VTEXT_LIBS_OWN, which leaves their functions their names.
#include "../linux/libs.h"

bool vt_libraries(void) { return true; }
