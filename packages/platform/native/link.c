// Links that go out of the app: opened, or only noted while windows are ghosts. Every platform's.
#include "link.h"

#include <stdlib.h>
#include <string.h>

#include "vui.h"

static int32_t noted;
static char *last;

void vui_links_noted(int32_t on) {
  if (!on == !noted) return;
  noted = on;
  free(last);
  last = NULL;
}

// The check of an address is link.velt's; this is for whoever calls past it. So no file, no \\host, and nothing that a program takes for one of
// its options.
static int leads_out(const char *url) { return !strncmp(url, "https:", 6) || !strncmp(url, "http:", 5) || !strncmp(url, "mailto:", 7); }

int32_t vui_open_link(const char *url) {
  if (!leads_out(url)) return 0;
  if (!noted) return vui_link_out(url);
  free(last);
  size_t size = strlen(url) + 1;
  last = malloc(size);
  if (last) memcpy(last, url, size);
  return 1;
}
const char *vui_test_link(void) { return last ? last : ""; }
