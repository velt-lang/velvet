// The files that another program lets go over a window, whichever window system: both hand them over as `text/uri-list`.
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

#include "linux.h"

static int digit(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  c |= 0x20;
  return c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
}
// Whether the host of a file's address is this machine. Another's files are no files here.
static int is_here(const char *host, size_t n) {
  char mine[256] = "";
  if (gethostname(mine, sizeof mine - 1)) mine[0] = 0;
  return !n || (n == 9 && !strncasecmp(host, "localhost", n)) || (n == strlen(mine) && !strncasecmp(host, mine, n));
}
// Writes the path of one line and its \n. Gives how much that was; 0: it is no file that a program could be told of.
static size_t path_of(const char *from, const char *end, char *to) {
  if (end - from < 6 || strncasecmp(from, "file:", 5)) return 0;
  from += 5;
  if (from[0] == '/' && from + 1 < end && from[1] == '/') {
    const char *host = from += 2;
    while (from < end && *from != '/') from++;
    if (!is_here(host, (size_t)(from - host))) return 0;
  }
  if (from == end || *from != '/') return 0;
  size_t n = 0;
  while (from < end) {
    char c = *from++;
    if (c == '%') {
      int high = from < end ? digit(from[0]) : -1, low = high >= 0 && from + 1 < end ? digit(from[1]) : -1;
      if (low < 0) return 0;
      c = (char)(high << 4 | low);
      from += 2;
    }
    // One in a path would make two of it.
    if (!c || c == '\n') return 0;
    to[n++] = c;
  }
  // A name of other bytes than UTF-8's can't be told, and a mended one would be another file's.
  to[n] = 0;
  char *valid = vui_valid(to);
  int same = !strcmp(valid, to);
  free(valid);
  if (!same) return 0;
  to[n++] = '\n';
  return n;
}
char *vui_paths_of(const char *uris) {
  // Never longer than they were, but for the \n of a last line without one.
  char *paths = malloc(strlen(uris) + 2);
  size_t n = 0;
  while (*uris) {
    const char *end = uris + strcspn(uris, "\r\n");
    n += path_of(uris, end, paths + n); // a comment (#) is no file either
    uris = end + strspn(end, "\r\n");
  }
  paths[n] = 0;
  return paths;
}
