// velvet/files (internal), Android: which file the app's package is. The system's side of the app (packages/platform's host, which has
// Java to ask) says it once, before the app begins, by a word that it names as a weak one: an app without this package links and runs.
#include <stdlib.h>
#include <string.h>

#include "../files.h"

static char *packed;

// `path`: the package's file, UTF-8. Said once, on the first thread, before any of the app's code runs.
void vfiles_packed_in(const char *path) {
  free(packed);
  packed = path ? strdup(path) : NULL;
}
// "": nobody said.
const char *vfiles_packed(void) { return packed ? packed : ""; }
