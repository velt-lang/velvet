// Where a user's programs keep their settings: $XDG_CONFIG_HOME, else .config in the home folder (XDG Base Directory).
#define _GNU_SOURCE
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "linux.h"

// `path` and `rest`, without slashes at the end of `path`; NULL when it isn't whole: the rules say to pass by such a one.
static const char *joined(const char *path, const char *rest) {
  static char *kept;
  if (!path || path[0] != '/') return NULL;
  size_t n = strlen(path);
  while (n > 1 && path[n - 1] == '/') n--;
  free(kept);
  kept = NULL;
  return asprintf(&kept, "%.*s%s", (int)n, path, rest) < 0 ? NULL : kept;
}

const char *vui_settings_folder(void) {
  const char *given = joined(getenv("XDG_CONFIG_HOME"), "");
  if (given) return given;
  const char *home = joined(getenv("HOME"), "/.config");
  if (home) return home;
  struct passwd *me = getpwuid(getuid());
  return me ? joined(me->pw_dir, "/.config") : NULL;
}
