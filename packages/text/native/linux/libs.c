// The libraries of libs.h, opened.
#define VTEXT_LIBS_OWN
#include "libs.h"

#include <dlfcn.h>
#include <stdio.h>

#define DEFINE(name) __typeof__(name) *vt_##name;
FREETYPE_FUNCTIONS(DEFINE)
HARFBUZZ_FUNCTIONS(DEFINE)
FONTCONFIG_FUNCTIONS(DEFINE)

#define FIND(name) \
  if (!(*(void **)&vt_##name = dlsym(lib, #name)) && !missing) missing = #name;

static bool found(const char *file, const char *missing) {
  if (missing) fprintf(stderr, "velvet: no text can be drawn: %s has no %s: it is missing or too old\n", file, missing);
  return !missing;
}

bool vt_libraries(void) {
  static int there = -1;
  if (there >= 0) return there;
  static const char *const files[] = {"libfreetype.so.6", "libharfbuzz.so.0", "libfontconfig.so.1"};
  there = 1;
  for (int i = 0; i < 3; i++) {
    void *lib = dlopen(files[i], RTLD_NOW | RTLD_LOCAL);
    const char *missing = NULL;
    if (!lib) {
      fprintf(stderr, "velvet: no text can be drawn: this system has no %s\n", files[i]);
      there = 0;
      continue;
    }
    if (i == 0) {
      FREETYPE_FUNCTIONS(FIND)
    } else if (i == 1) {
      HARFBUZZ_FUNCTIONS(FIND)
    } else {
      FONTCONFIG_FUNCTIONS(FIND)
    }
    if (!found(files[i], missing)) there = 0;
  }
  return there;
}
