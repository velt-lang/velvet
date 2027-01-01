// native/link.c, without a system: what begins otherwise than a page or a mail goes nowhere, and a ghost's link never to the system. It says
// nothing when all is well. tests/chosen.test.velt builds and runs it.
#include <stdio.h>
#include <string.h>

#include "../native/link.h"
#include "../native/vui.h"

static int handed, can = 1;
int32_t vui_link_out(const char *url) {
  (void)url;
  handed++;
  return can;
}

static int wrong;
#define HOLDS(what) ((what) ? (void)0 : (void)(wrong = 1, printf("line %d: not %s\n", __LINE__, #what)))

int main(void) {
  static const char *const BAD[] = {"", "-x", "--help", "file:///etc/passwd", "\\\\host\\a", "/a", "javascript:x", "HTTPS://a", " https://a", "http"};
  for (size_t i = 0; i < sizeof BAD / sizeof *BAD; i++) HOLDS(!vui_open_link(BAD[i]) && !handed);
  HOLDS(vui_open_link("https://a") && handed == 1 && !*vui_test_link());
  HOLDS(vui_open_link("http://a") && vui_open_link("mailto:a") && handed == 3);
  can = 0;
  HOLDS(!vui_open_link("https://a") && handed == 4);
  vui_links_noted(1);
  HOLDS(!*vui_test_link());
  HOLDS(vui_open_link("https://b") && handed == 4 && !strcmp(vui_test_link(), "https://b"));
  HOLDS(!vui_open_link("file:///b") && !strcmp(vui_test_link(), "https://b"));
  vui_links_noted(1);
  HOLDS(!strcmp(vui_test_link(), "https://b"));
  vui_links_noted(0);
  HOLDS(!*vui_test_link());
  return wrong;
}
