// platform (internal): native/linux/clip.c, a text that comes through a pipe, as on Wayland, from whoever writes into
// it. linux.test.velt builds and runs it with all of native/common and native/linux, and a limit of 4 MB.
#include <errno.h>
#include <poll.h>
#include <pthread.h>

#include "paste.h"

enum { ENDLESS = -1, SLOW = -2, STOPS = -3 }; // or so many bytes
static long kind;
static int end_of_it;
static _Atomic long wrote;
static _Atomic int refused; // the reader closed the pipe
static void *writer(void *none) {
  static char some[65536];
  memset(some, 'x', sizeof some);
  long left = kind >= 0 ? kind : kind == STOPS ? 1000 : kind == SLOW ? 3000 : 1L << 40; // slow: 6 seconds
  while (left > 0) {
    ssize_t n = write(end_of_it, some, kind == SLOW ? 1 : left < 65536 ? (size_t)left : sizeof some);
    if (n < 0) {
      refused = errno == EPIPE;
      break;
    }
    wrote += n;
    left -= n;
    if (kind == SLOW) usleep(2000);
  }
  if (kind == STOPS) {
    struct pollfd p = {.fd = end_of_it};
    refused = poll(&p, 1, 6000) == 1; // POLLERR: nobody reads
  }
  close(end_of_it);
  return none;
}
static vui_system piped;
static pthread_t thread;
static void ask(vui_window *w) {
  int ends[2];
  if (pipe(ends)) return;
  end_of_it = ends[1];
  wrote = refused = 0;
  pthread_create(&thread, NULL, writer, NULL);
  vui_clip_take(ends[0], w->on);
}

int main(void) {
  signal(SIGPIPE, SIG_IGN);
  vui_begin();
  vui_test_ghosts(1);
  vui_window *w = vui_window_open("", 0, 0, 100, 100, 0, 0);
  piped = vui_ghosts;
  piped.ask_clipboard = ask;
  piped.clipboard_over = vui_clip_over;
  w->on = &piped;

  for (int over = 0; over < 2; over++) {
    kind = VUI_PASTE_MOST + over;
    paste(w);
    HOLDS(came == (over ? -1 : VUI_PASTE_MOST));
    pthread_join(thread, NULL);
  }
  // One who never stops: nothing, and not much more is taken than what is allowed.
  kind = ENDLESS;
  paste(w);
  pthread_join(thread, NULL);
  HOLDS(came == -1 && refused && wrote < VUI_PASTE_MOST + (1 << 20));
  // One who is slow, and one who stops in the middle: once the time is over nobody reads any more.
  for (kind = SLOW; kind >= STOPS; kind--) {
    double took = paste(w);
    HOLDS(came == -1 && took > 1.4);
    pthread_join(thread, NULL);
    HOLDS(refused);
  }
  // The same when the window is closed meanwhile; and the next one hears nothing of it.
  vui_window *other = vui_window_open("", 0, 0, 100, 100, 0, 0);
  other->on = &piped;
  kind = SLOW;
  vui_window_ask_clipboard(other);
  vui_window_close(other);
  pthread_join(thread, NULL);
  HOLDS(refused);
  // Two who ask: one that is closed takes nothing from the other.
  other = vui_window_open("", 0, 0, 100, 100, 0, 0);
  other->on = &piped;
  kind = 3;
  other->clip_asked = 1;
  w->clip_asked = 1;
  ask(w);
  vui_window_close(other);
  HOLDS(vui_clip_fd() >= 0);
  pthread_join(thread, NULL);
  while (vui_next_event().kind) {
  }
  while (w->clip_asked) vui_clip_read();
  came = -2;
  look(NULL);
  HOLDS(came == 3);
  // One turn of the loop takes a part only. (A file has all of it at once, however slow this machine is.)
  FILE *file = tmpfile();
  for (int i = 0; i < 3 << 20; i++) putc('y', file);
  fflush(file);
  rewind(file);
  w->clip_asked = 1;
  vui_clip_take(dup(fileno(file)), &piped);
  vui_clip_read();
  HOLDS(w->clip_asked == 1);
  int turns = 1;
  while (w->clip_asked && turns < 100) vui_clip_read(), turns++;
  HOLDS(turns > 2 && turns < 10);
  came = -2;
  look(NULL);
  HOLDS(came == 3 << 20);
  fclose(file);

  vui_window_close(w);
  vui_end();
  return wrong;
}
