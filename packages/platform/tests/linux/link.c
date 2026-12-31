// platform (internal): native/linux/link.c with an xdg-open of its own, which writes down what it was given: the address as it is, in one piece, none
// of our files, and no trace left in the list of processes. linux.test.velt builds and runs it.
#define _GNU_SOURCE // (as link.c, which comes after these)
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "../../native/linux/link.c"

static int wrong;
#define HOLDS(what) ((what) ? (void)0 : (void)(wrong = 1, printf("line %d: not %s\n", __LINE__, #what)))
static void rest(void) { nanosleep(&(struct timespec){0, 5000000}, NULL); }

int main(void) {
  char folder[] = "/tmp/velvet-link-XXXXXX", program[64], said[64];
  if (!mkdtemp(folder)) return 1;
  snprintf(program, sizeof program, "%s/xdg-open", folder);
  snprintf(said, sizeof said, "%s/said", folder);
  setenv("SAID", said, 1);
  char path[256];
  snprintf(path, sizeof path, "%s:/usr/bin:/bin", folder);

  setenv("PATH", folder, 1);
  HOLDS(!vui_link_out("https://a")); // no such program

  setenv("PATH", path, 1);
  FILE *script = fopen(program, "w");
  fputs("#!/bin/sh\n[ -e /proc/$$/fd/77 ] && mine=ours\necho \"$# $1 ${mine:-none} $(ps -o sid= -p $$ | tr -d ' ') $$\" > \"$SAID.new\"\nmv \"$SAID.new\" \"$SAID\"\n", script);
  fclose(script);
  chmod(program, 0700);
  HOLDS(dup2(1, 77) == 77);
  const char *url = "https://a/$(touch x);b?c='d'&e=*#f";
  HOLDS(vui_link_out(url));
  FILE *f = NULL;
  for (int i = 0; i < 2000 && !(f = fopen(said, "r")); i++) rest();
  char line[256] = "", want[256];
  int session = 0, process = 1;
  if (f) {
    HOLDS(fgets(line, sizeof line, f));
    fclose(f);
  }
  snprintf(want, sizeof want, "1 %s none ", url);
  HOLDS(!strncmp(line, want, strlen(want)));
  if (strncmp(line, want, strlen(want))) printf("it is: %s\n", line);
  else sscanf(line + strlen(want), "%d %d", &session, &process);
  HOLDS(session == process);
  // Waited for by a thread of its own: soon we have no child any more.
  int gone = 0;
  for (int i = 0; i < 2000 && !gone; i++) {
    siginfo_t one;
    gone = waitid(P_ALL, 0, &one, WEXITED | WNOHANG | WNOWAIT) && errno == ECHILD;
    if (!gone) rest();
  }
  HOLDS(gone);
  unlink(said);
  unlink(program);
  rmdir(folder);
  return wrong;
}
