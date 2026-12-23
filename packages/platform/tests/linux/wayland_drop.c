// platform (internal): native/linux/wayland_drop.c, and the parts of a window that take the pointer, on a compositor of the
// test's own (Weston, without a screen). linux.test.velt builds and runs it with the rest of native/common and native/linux.
#define _GNU_SOURCE
#include "../../native/linux/libs.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
// There is no mouse without a screen, so nobody drags anything: the offers are the test's, and it hears what is said of
// them. This is what a compositor of version 3 has of one.
typedef struct {
  int kinds, version, fd;
} offer;
static char said[512];
static void say_it(const char *format, ...) {
  va_list list;
  va_start(list, format);
  vsnprintf(said + strlen(said), sizeof said - strlen(said), format, list);
  va_end(list);
}
#define wl_data_offer_get_user_data(o) ((void *)(intptr_t)((offer *)(void *)(o))->kinds)
#define wl_data_offer_set_user_data(o, k) (((offer *)(void *)(o))->kinds = (int)(intptr_t)(k))
#undef wl_proxy_get_version
#define wl_proxy_get_version(o) ((uint32_t)((offer *)(void *)(o))->version)
#define wl_data_offer_accept(o, serial, kind) say_it("%s %u; ", (kind) ? (kind) : "no", serial)
#define wl_data_offer_set_actions(o, some, best) say_it("action %u %u; ", some, best)
#define wl_data_offer_finish(o) say_it("finished; ")
#define wl_data_offer_destroy(o) say_it("gone; ")
#define wl_data_offer_receive(o, kind, to) (say_it("asked for %s; ", kind), ((offer *)(void *)(o))->fd = dup(to))
#include "../../native/linux/wayland_drop.c"

#include "weston.h"

#define SAID(what) (strcmp(said, what) ? (void)(wrong = 1, printf("line %d: said %s\n         not %s\n", __LINE__, said, what)) : (void)0, said[0] = 0)
static char dropped[256];
static void look(void) {
  dropped[0] = 0;
  for (vui_event e; (e = vui_next_event()).kind;) {
    size_t n = strlen(dropped);
    if (e.kind != VUI_DROP) continue;
    if (e.b == VUI_DROP_OVER) snprintf(dropped + n, sizeof dropped - n, "over %g,%g; ", e.x, e.y);
    if (e.b == VUI_DROP_LEAVE) snprintf(dropped + n, sizeof dropped - n, "leave; ");
    if (e.b == VUI_DROP_FILES) snprintf(dropped + n, sizeof dropped - n, "files %g,%g %s; ", e.x, e.y, e.text);
  }
}
#define DROPPED(what) (look(), strcmp(dropped, what) ? (void)(wrong = 1, printf("line %d: told %s\n         not %s\n", __LINE__, dropped, what)) : (void)0)

static offer files_of_3 = {.version = 3};
#define OFFER(o) ((struct wl_data_offer *)(void *)&(o))
static struct wl_surface *surface;
static void turn(void *context) {
  (void)context;
  if (vui_drop_fd() < 0) vui_stop();
}
// The other program writes this (NULL: nothing), and the loop reads it to its end.
static void hand_over(offer *o, const char *uris) {
  if (uris && write(o->fd, uris, strlen(uris)) != (ssize_t)strlen(uris)) puts("can't write"), exit(1);
  close(o->fd);
  vui_after(5, NULL, stop_loop, 0);
  vui_run(turn, NULL);
  vui_never(NULL);
}

int main(void) {
  alarm(60);
  start_weston();
  vui_begin();
  vui_window *w = vui_window_open("", 0, 0, 200, 100, 2, VUI_WINDOW_CLEAR | VUI_WINDOW_ON_TOP);
  if (!w) return puts("no window"), 1;
  surface = ((vui_handle *)vui_window_surface(w))->surface;
  // Every surface may be clear, and no program puts its window above others.
  HOLDS(vui_window_flags(w) == VUI_WINDOW_CLEAR && !vui_window_set_on_top(w, 1));
  vui_window_set_solid(w, (double[]){0, 0, 50, 100}, 1); // before it shows, too
  vui_window_set_visible(w, 1);

  vui_wayland_offers(OFFER(files_of_3), "text/plain");
  HOLDS(!files_of_3.kinds);
  vui_wayland_offers(OFFER(files_of_3), "text/uri-list");
  vui_wayland_offer_may(OFFER(files_of_3), 1 | 2 /* copy and move */);

  // Not until the window says so; then at once, under a pointer that stands still.
  vui_wayland_drag_in(7, surface, 10, 20, OFFER(files_of_3));
  SAID("no 7; action 0 0; ");
  vui_window_take_files(w, 1);
  SAID("text/uri-list 7; action 1 1; ");
  DROPPED("over 10,20; ");
  vui_wayland_drag(20, 20);
  SAID("");
  vui_wayland_drag(60, 20); // a hole
  SAID("no 7; action 0 0; ");
  DROPPED("over 20,20; leave; ");
  vui_wayland_dropped();
  SAID("gone; ");
  DROPPED("");
  vui_window_set_solid(w, NULL, -1);

  // Let go. The compositor says that it left, too.
  vui_wayland_drag_in(8, surface, 60, 20, OFFER(files_of_3));
  vui_wayland_offer_agreed(OFFER(files_of_3), 1);
  vui_wayland_dropped();
  vui_wayland_drag_out();
  SAID("text/uri-list 8; action 1 1; asked for text/uri-list; ");
  DROPPED("over 60,20; ");
  hand_over(&files_of_3, "file:///a%20b\r\nfile:///c\r\n");
  DROPPED("files 60,20 /a b\n/c\n; ");
  SAID("finished; gone; ");
  // No file in it: nobody took it.
  vui_wayland_drag_in(9, surface, 60, 20, OFFER(files_of_3));
  vui_wayland_dropped();
  said[0] = 0;
  hand_over(&files_of_3, "https://example.com/\r\n");
  DROPPED("over 60,20; leave; ");
  SAID("gone; ");
  // Nothing was agreed on: to say that it is finished would end the connection.
  vui_wayland_offer_agreed(OFFER(files_of_3), 0);
  vui_wayland_drag_in(9, surface, 60, 20, OFFER(files_of_3));
  vui_wayland_dropped();
  said[0] = 0;
  hand_over(&files_of_3, "file:///a");
  DROPPED("over 60,20; files 60,20 /a\n; ");
  SAID("gone; ");
  // An older compositor knows no actions.
  offer old = {.kinds = VUI_OFFER_FILES, .version = 2};
  vui_wayland_drag_in(10, surface, 60, 20, OFFER(old));
  vui_wayland_dropped();
  hand_over(&old, "file:///a");
  DROPPED("over 60,20; files 60,20 /a\n; ");
  SAID("text/uri-list 10; asked for text/uri-list; gone; ");

  // Text, files that may only be moved, and a drag that is only for its own program.
  offer text = {.kinds = 1, .version = 3}, moves = {.kinds = VUI_OFFER_FILES, .version = 3};
  vui_wayland_offer_may(OFFER(moves), 2);
  vui_wayland_drag_in(11, surface, 60, 20, OFFER(text));
  vui_wayland_drag_out();
  SAID("no 11; action 0 0; gone; ");
  vui_wayland_drag_in(12, surface, 60, 20, OFFER(moves));
  vui_wayland_drag_out();
  SAID("no 12; action 0 0; gone; ");
  vui_wayland_drag_in(13, surface, 60, 20, NULL);
  vui_wayland_dropped();
  SAID("");
  DROPPED("");

  // The other program hands over nothing: an older one's time is no matter of this one.
  vui_wayland_drag_in(14, surface, 60, 20, OFFER(files_of_3));
  vui_wayland_dropped();
  said[0] = 0;
  late(w, landed.round - 1);
  DROPPED("over 60,20; ");
  late(w, landed.round);
  DROPPED("leave; ");
  SAID("gone; ");
  HOLDS(vui_drop_fd() < 0);
  close(files_of_3.fd);

  // The window closes while one is over it, and while it waits for the paths of another.
  vui_wayland_drag_in(15, surface, 60, 20, OFFER(files_of_3));
  vui_wayland_dropped();
  vui_wayland_drag_in(16, surface, 60, 20, OFFER(files_of_3));
  said[0] = 0;
  vui_window_close(w);
  SAID("no 16; action 0 0; gone; ");
  HOLDS(vui_drop_fd() < 0);
  vui_wayland_drag(61, 20);
  vui_wayland_drag_out();
  SAID("gone; ");
  close(files_of_3.fd);
  vui_end();
  return wrong;
}
