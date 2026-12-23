// platform (internal): native/linux/x11_drop.c on an X server of the test's own (Xvfb), with another program that drags
// files over a window. linux.test.velt builds and runs it with the rest of native/common and native/linux.
#define _GNU_SOURCE
#include "../../native/linux/x11_drop.c"

#include "server.h"

#include "other.h"

static vui_window *w;
static void tell(const char *name, long a, long b, long c, long d) {
  XEvent m = {.xclient = {.type = ClientMessage, .window = window_in(w), .message_type = named(name), .format = 32,
                          .data.l = {(long)their, a, b, c, d}}};
  o_XSendEvent(other, window_in(w), False, NoEventMask, &m);
  settle();
}
static void enter(void) { tell("XdndEnter", 5L << 24, (long)named("text/plain"), (long)named("text/uri-list"), 0); }
static void over(int x, int y) { tell("XdndPosition", 0, (long)x << 16 | y, 7, (long)named("XdndActionMove")); }

// What the other program was asked and answered, as text.
static char heard[512];
static XSelectionRequestEvent request;
static void listen(void) {
  heard[0] = 0;
  while (o_XPending(other)) {
    XEvent e;
    size_t n = strlen(heard);
    o_XNextEvent(other, &e);
    if (e.type == SelectionRequest) {
      request = e.xselectionrequest;
      snprintf(heard + n, sizeof heard - n, "asked%s; ", request.target == named("text/uri-list") && request.time == 9 ? "" : " wrongly");
    }
    if (e.type != ClientMessage) continue;
    const long *l = e.xclient.data.l;
    int copy = (Atom)l[e.xclient.message_type == named("XdndStatus") ? 4 : 2] == named("XdndActionCopy");
    if (e.xclient.message_type == named("XdndStatus")) snprintf(heard + n, sizeof heard - n, "%s%s; ", l[1] & 1 ? "yes" : "no", copy ? ", copy" : "");
    if (e.xclient.message_type == named("XdndFinished")) snprintf(heard + n, sizeof heard - n, "finished %ld%s; ", l[1], copy ? ", copy" : "");
  }
}
#define HEARD(what) (listen(), strcmp(heard, what) ? (void)(wrong = 1, printf("line %d: heard %s\n          not %s\n", __LINE__, heard, what)) : (void)0)
static void hand_over(const char *uris) {
  XSelectionEvent answer = {.type = SelectionNotify, .requestor = request.requestor, .selection = request.selection,
                            .target = request.target, .time = request.time, .property = uris ? request.property : None};
  if (uris) o_XChangeProperty(other, request.requestor, request.property, request.target, 8, PropModeReplace, (const unsigned char *)uris, (int)strlen(uris));
  o_XSendEvent(other, request.requestor, False, 0, (XEvent *)&answer);
  settle();
}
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
static int aware(void) {
  Atom type;
  int format;
  unsigned long n = 0, rest;
  unsigned char *data = NULL;
  settle();
  o_XGetWindowProperty(other, window_in(w), named("XdndAware"), 0, 1, False, XA_ATOM, &type, &format, &n, &rest, &data);
  int version = n ? (int)*(long *)(void *)data : 0;
  if (data) o_XFree(data);
  return version;
}

int main(void) {
  alarm(60);
  start_xvfb();
  vui_begin();
  w = vui_window_open("", 100, 50, 200, 100, 2, VUI_WINDOW_CLEAR);
  if (!w) return puts("no window"), 1;
  start_other(w);
  vui_window_set_visible(w, 1);
  o_XSetSelectionOwner(other, named("XdndSelection"), their, CurrentTime);

  // It can be dropped on only once it says so.
  HOLDS(!aware());
  vui_window_take_files(w, 1);
  HOLDS(aware() == 5);

  enter();
  over(110, 70);
  DROPPED("over 10,20; ");
  over(110, 70);
  over(120, 70);
  DROPPED("over 20,20; ");
  HEARD("yes, copy; yes, copy; yes, copy; ");
  tell("XdndDrop", 0, 9, 0, 0);
  HEARD("asked; ");
  over(130, 70); // too late, and nobody's
  DROPPED("");
  hand_over("file:///a%20b\r\nfile:///c\r\n");
  DROPPED("files 20,20 /a b\n/c\n; ");
  HEARD("finished 1, copy; ");

  // Taken away; and no files in it.
  enter();
  over(110, 70);
  tell("XdndLeave", 0, 0, 0, 0);
  DROPPED("over 10,20; leave; ");
  tell("XdndEnter", 5L << 24, (long)named("text/plain"), 0, 0);
  over(110, 70);
  tell("XdndDrop", 0, 9, 0, 0);
  DROPPED("");
  HEARD("yes, copy; no; finished 0; ");
  // More kinds than a message holds.
  Atom kinds[] = {named("a"), named("b"), named("c"), named("text/uri-list")};
  o_XChangeProperty(other, their, named("XdndTypeList"), XA_ATOM, 32, PropModeReplace, (unsigned char *)kinds, 4);
  tell("XdndEnter", 5L << 24 | 1, (long)kinds[0], (long)kinds[1], (long)kinds[2]);
  over(110, 70);
  HEARD("yes, copy; ");
  tell("XdndLeave", 0, 0, 0, 0);
  DROPPED("over 10,20; leave; ");

  // A hole takes none, and the program may change its mind.
  vui_window_set_solid(w, (double[]){0, 0, 50, 100}, 1);
  enter();
  over(110, 70);
  over(160, 70);
  DROPPED("over 10,20; leave; ");
  tell("XdndDrop", 0, 9, 0, 0);
  HEARD("yes, copy; no; finished 0; ");
  vui_window_set_solid(w, NULL, -1);

  // Let go, but only a link of a browser's; and nothing comes after all.
  enter();
  over(110, 70);
  tell("XdndDrop", 0, 9, 0, 0);
  HEARD("yes, copy; asked; ");
  hand_over("https://example.com/\r\n");
  DROPPED("over 10,20; leave; ");
  HEARD("finished 0; ");
  enter();
  over(110, 70);
  tell("XdndDrop", 0, 9, 0, 0);
  HEARD("yes, copy; asked; ");
  hand_over(NULL);
  DROPPED("over 10,20; leave; ");
  HEARD("finished 0; ");
  enter();
  over(110, 70);
  tell("XdndDrop", 0, 9, 0, 0);
  HEARD("yes, copy; asked; ");
  late(w, drag.round - 1); // an older one's time is no matter of this one
  DROPPED("over 10,20; ");
  late(w, drag.round);
  settle();
  DROPPED("leave; ");
  HEARD("finished 0; ");

  // The other program ends in the middle of it.
  enter();
  over(110, 70);
  o_XDestroyWindow(other, their);
  settle();
  DROPPED("over 10,20; leave; ");
  HOLDS(!drag.source);
  their = o_XCreateSimpleWindow(other, desk, 0, 0, 1, 1, 0, 0, 0);
  listen();

  // The window closes while it waits for the paths.
  o_XSetSelectionOwner(other, named("XdndSelection"), their, CurrentTime);
  enter();
  over(110, 70);
  tell("XdndDrop", 0, 9, 0, 0);
  HEARD("yes, copy; asked; ");
  vui_window_take_files(w, 0);
  HOLDS(!aware());
  vui_window_close(w);
  HOLDS(!drag.source && !drag.w);
  settle();
  HEARD("finished 0; ");
  vui_end();
  return wrong;
}
