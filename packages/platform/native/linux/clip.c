// The clipboard, whichever window system: on Linux it is a promise. The program that copied keeps the text, and gives it
// to each that asks. (So it is gone when that program ends, unless the desktop keeps a copy.)
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "linux.h"

static char *mine; // what this program copied last, while nobody else copied since
const char *vui_clip_mine(void) { return mine; }
void vui_clip_keep(const char *text) {
  free(mine);
  mine = text ? strcpy(malloc(strlen(text) + 1), text) : NULL;
}

int vui_clip_answer_mine(vui_window *w) {
  if (mine) vui_told_clipboard(w->on, mine);
  return mine != NULL;
}

// --- Giving it: by a pipe, whose reader may be slow, or gone. On a thread of its own, so nobody waits.

typedef struct {
  int fd;
  char *text;
} gift;
static void *give(void *data) {
  gift *g = data;
  // A reader that went makes a signal, which would end the program.
  sigset_t pipe;
  sigemptyset(&pipe);
  sigaddset(&pipe, SIGPIPE);
  pthread_sigmask(SIG_BLOCK, &pipe, NULL);
  fcntl(g->fd, F_SETFL, O_NONBLOCK);
  size_t n = strlen(g->text), at = 0;
  while (at < n) {
    ssize_t some = write(g->fd, g->text + at, n - at);
    if (some > 0) at += (size_t)some;
    struct pollfd p = {.fd = g->fd, .events = POLLOUT};
    if (some < 0 && ((errno != EAGAIN && errno != EINTR) || poll(&p, 1, 10000) == 0)) break;
  }
  close(g->fd);
  free(g->text);
  free(g);
  return NULL;
}
void vui_clip_give(int fd) {
  gift *g = malloc(sizeof *g);
  *g = (gift){fd, strcpy(malloc(mine ? strlen(mine) + 1 : 1), mine ? mine : "")};
  pthread_t t;
  if (pthread_create(&t, NULL, give, g)) give(g);
  else pthread_detach(t);
}

// --- Taking it: the loop waits on the pipe's end.

static int from = -1;
static char *got;
static size_t length, room;
static const vui_system *asker;
static void stop(void) {
  if (from >= 0) close(from);
  from = -1;
  free(got);
  got = NULL;
  length = room = 0;
}
void vui_clip_take(int fd, const vui_system *on) {
  stop();
  fcntl(fd, F_SETFL, O_NONBLOCK);
  from = fd;
  asker = on;
}
int vui_clip_fd(void) { return from; }
static void end(const char *text) {
  vui_told_clipboard(asker, text);
  stop();
}
// Not all at once: the loop comes back for the rest, and does other things between.
void vui_clip_read(void) {
  for (size_t before = length; length - before < 1 << 20;) {
    if (length + 65536 > room) {
      size_t more = 2 * room + 65537;
      char *larger = realloc(got, more);
      if (!larger) return end(NULL);
      got = larger;
      room = more;
    }
    ssize_t n = read(from, got + length, 65536);
    if (n > 0) {
      length += (size_t)n;
      if (length > VUI_PASTE_MOST) return end(NULL);
      continue;
    }
    if (n < 0 && (errno == EAGAIN || errno == EINTR)) return;
    got[length] = 0;
    return end(n == 0 ? got : NULL);
  }
}
void vui_clip_over(void) { stop(); }
