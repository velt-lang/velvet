// platform (internal): native/linux/drop.c, the paths in what another program hands over. linux.test.velt builds and runs
// it with the rest of native/common and native/linux.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../../native/linux/linux.h"

static int wrong;
static void gives(int line, const char *uris, const char *paths) {
  char *got = vui_paths_of(uris);
  if (strcmp(got, paths)) wrong = 1, printf("line %d: \"%s\" gave \"%s\"\n", line, uris, got);
  free(got);
}
#define GIVES(uris, paths) gives(__LINE__, uris, paths)

int main(void) {
  GIVES("", "");
  GIVES("file:///a\r\nfile:///b/c.txt\r\n", "/a\n/b/c.txt\n");
  GIVES("file:///a\nfile:///b", "/a\n/b\n"); // not every program ends a line as it should
  GIVES("# from a list\r\n\r\nfile:///a\r\n", "/a\n");
  GIVES("file:///a%20b/%C3%A9%c3%a9%25.png\r\n", "/a b/\xc3\xa9\xc3\xa9%.png\n");
  GIVES("file:/old\r\nFILE:///large\r\n", "/old\n/large\n");
  // No files, or none that can be told.
  GIVES("https://example.com/a\r\nfile:///a\r\nfile\r\nfile:\r\nfile://\r\nfile:a\r\n", "/a\n");
  GIVES("file:///a%0Ab\r\nfile:///a%00b\r\nfile:///a%2\r\nfile:///a%zz\r\nfile:///a%\r\nfile:///%E9\r\n", "");
  // Another machine's, and this one's by its names.
  GIVES("file://localhost/a\r\nfile://LocalHost/b\r\nfile://elsewhere.example/c\r\nfile://localhos/d\r\n", "/a\n/b\n");
  char host[256] = "", uri[600];
  if (gethostname(host, sizeof host - 1) || !host[0]) return puts("this machine has no name"), 1;
  snprintf(uri, sizeof uri, "file://%s/a\r\nfile://%s.not/b", host, host);
  GIVES(uri, "/a\n");
  return wrong;
}
