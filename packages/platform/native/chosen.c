// What the user chose in the system's dialog: which paths can be told, and how. Every platform's.
#include "chosen.h"

#include <stdlib.h>
#include <string.h>

// Whether `s` is UTF-8, by Unicode's table of its well-formed bytes.
static int is_utf8(const char *s) {
  const unsigned char *p = (const unsigned char *)s;
  while (*p) {
    unsigned char c = *p++, least = 0x80, most = 0xBF;
    int more = c < 0x80 ? 0 : c >= 0xC2 && c < 0xE0 ? 1 : (c & 0xF0) == 0xE0 ? 2 : c >= 0xF0 && c < 0xF5 ? 3 : -1;
    if (more < 0) return 0;
    if (c == 0xE0) least = 0xA0;
    if (c == 0xED) most = 0x9F;
    if (c == 0xF0) least = 0x90;
    if (c == 0xF4) most = 0x8F;
    for (; more; more--, least = 0x80, most = 0xBF) {
      if (*p < least || *p > most) return 0;
      p++;
    }
  }
  return 1;
}
static int can_tell(const char *path) { return path && *path && !strchr(path, '\n') && is_utf8(path); }

void vui_push_chosen(vui_window *w, int32_t chosen, const char *const *paths, int64_t count) {
  vui_event e;
  memset(&e, 0, sizeof e);
  e.kind = VUI_CHOSEN;
  e.window = w;
  e.a = chosen;
  if (chosen == VUI_CHOSEN_PATHS) {
    size_t size = 1;
    for (int64_t i = 0; i < count; i++) if (can_tell(paths[i])) size += strlen(paths[i]) + 1;
    char *to = size > 1 ? e.text = malloc(size) : NULL;
    for (int64_t i = 0; to && i < count; i++) {
      if (!can_tell(paths[i])) continue;
      size_t n = strlen(paths[i]);
      memcpy(to, paths[i], n);
      to[n] = '\n';
      to += n + 1;
    }
    if (to) *to = 0;
    else e.a = VUI_CHOSEN_CANNOT;
  }
  vui_push(e);
  vui_wake(NULL);
}

void vui_push_chosen_marked(vui_window *w, int32_t chosen, const char *marked) {
  int64_t count = 0;
  for (const char *p = marked; *p; p++) count += *p == VUI_TEST_PATH_END;
  char *all = malloc(strlen(marked) + 1);
  const char **paths = calloc((size_t)count + 1, sizeof *paths);
  if (all && paths) {
    char *at = strcpy(all, marked);
    for (int64_t i = 0; i < count; i++) {
      paths[i] = at;
      at = strchr(at, VUI_TEST_PATH_END);
      *at++ = 0;
    }
  }
  vui_push_chosen(w, chosen, paths, all && paths ? count : 0);
  free(paths);
  free(all);
}
