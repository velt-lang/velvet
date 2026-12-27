// platform (internal): native/linux/x11_clip.c on an X server of its own (Xvfb), with another program that has the
// clipboard and gives it in all the ways it may. linux.test.velt builds and runs it with all of native/common and
// native/linux, and a limit of 4 MB.
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <dlfcn.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/wait.h>

#include "forked.h"
#include "paste.h"

#define FUNCTIONS(X) \
  X(XOpenDisplay) X(XInternAtom) X(XCreateSimpleWindow) X(XSetSelectionOwner) X(XNextEvent) X(XChangeProperty) X(XSelectInput) \
  X(XDeleteProperty) X(XSendEvent) X(XFlush) X(XSync)
#define DEFINE(name) static __typeof__(name) *x_##name;
FUNCTIONS(DEFINE)

// What the other program does when it is asked, and what it did.
enum { WHOLE, LARGE, LATIN, PIECES, PIECES_LARGE, ENDLESS, SLOW, STOPS, VANISHES };
static struct {
  _Atomic int does, ready;
  _Atomic long sent; // bytes, in pieces
} *shared;

static char many[65536];
static void owner(void) {
  prctl(PR_SET_PDEATHSIG, SIGKILL);
  void *lib = dlopen("libX11.so.6", RTLD_NOW);
#define FIND(name) *(void **)&x_##name = dlsym(lib, #name);
  FUNCTIONS(FIND)
  Display *d = x_XOpenDisplay(NULL);
  if (!d) _exit(1);
  Window me = x_XCreateSimpleWindow(d, DefaultRootWindow(d), 0, 0, 1, 1, 0, 0, 0);
  Atom clipboard = x_XInternAtom(d, "CLIPBOARD", False), incr = x_XInternAtom(d, "INCR", False);
  Atom utf8 = x_XInternAtom(d, "UTF8_STRING", False);
  x_XSetSelectionOwner(d, clipboard, me, CurrentTime);
  x_XSync(d, False);
  shared->ready = 1;
  memset(many, 'x', sizeof many);
  Atom at = None;
  Window to = None;
  int pieces = 0, does = 0;
  for (XEvent e;;) {
    x_XNextEvent(d, &e);
    if (e.type == SelectionRequest) {
      const XSelectionRequestEvent *r = &e.xselectionrequest;
      XSelectionEvent answer = {.type = SelectionNotify, .requestor = r->requestor, .selection = r->selection,
                                .target = r->target, .time = r->time, .property = r->property};
      does = shared->does;
      shared->sent = pieces = 0;
      to = r->requestor;
      at = r->property;
      long size = 4;
      if (does == LATIN && r->target != XA_STRING) {
        answer.property = None;
      } else if (does == LATIN) {
        x_XChangeProperty(d, to, at, XA_STRING, 8, PropModeReplace, (const unsigned char *)"caf\xe9", 4);
      } else if (does == WHOLE) {
        x_XChangeProperty(d, to, at, utf8, 8, PropModeReplace, (const unsigned char *)"whole", 5);
      } else if (does == LARGE) {
        for (long left = VUI_PASTE_MOST + 1; left > 0; left -= 65536)
          x_XChangeProperty(d, to, at, utf8, 8, PropModeAppend, (const unsigned char *)many, left < 65536 ? (int)left : 65536);
      } else {
        x_XSelectInput(d, to, PropertyChangeMask);
        x_XChangeProperty(d, to, at, incr, 32, PropModeReplace, (const unsigned char *)&size, 1);
      }
      x_XSendEvent(d, to, False, 0, (XEvent *)&answer);
      x_XFlush(d);
    } else if (e.type == PropertyNotify && e.xproperty.state == PropertyDelete && e.xproperty.atom == at && e.xproperty.window == to && does >= PIECES) {
      pieces++;
      if (does == STOPS && pieces == 3) continue;
      if (does == SLOW) usleep(5000);
      int n = does == PIECES ? (pieces <= 3 ? 1000 : 0) : does == PIECES_LARGE ? (pieces <= VUI_PASTE_MOST / 65536 + 1 ? 65536 : 0)
              : does == SLOW ? 10 : does == VANISHES ? 1000 : 65536;
      if (does == VANISHES && pieces == 3) continue;
      x_XChangeProperty(d, to, at, utf8, 8, PropModeReplace, (const unsigned char *)many, n);
      if (does == VANISHES && pieces == 2) x_XDeleteProperty(d, to, at);
      x_XFlush(d);
      shared->sent += n;
    }
  }
}

static pid_t server, other;
static void end_all(void) {
  if (other > 0) send_to(other, SIGKILL), waitpid(other, NULL, 0);
  if (server > 0) send_to(server, SIGTERM), waitpid(server, NULL, 0);
}
static int begin(void) {
  int ends[2];
  if (pipe(ends)) return 0;
  server = forked();
  if (!server) {
    prctl(PR_SET_PDEATHSIG, SIGTERM);
    char number[16];
    snprintf(number, sizeof number, "%d", ends[1]);
    if (!freopen("/dev/null", "w", stderr)) _exit(1);
    execlp("Xvfb", "Xvfb", "-displayfd", number, "-screen", "0", "640x480x24", "-noreset", "-nolisten", "tcp", (char *)NULL);
    _exit(1);
  }
  close(ends[1]);
  char display[16] = ":";
  // To the line's end, which comes by itself: a part of the number would be another server's.
  size_t n = 1;
  while (n < sizeof display - 1 && read(ends[0], display + n, 1) == 1 && display[n] != '\n') n++;
  close(ends[0]);
  if (n < 2 || display[n] != '\n') return 0;
  display[n] = 0;
  setenv("DISPLAY", display, 1);
  setenv("VELVET_DISPLAY", "x11", 1);
  shared = mmap(NULL, sizeof *shared, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
  other = forked();
  if (!other) owner();
  for (int i = 0; i < 2000 && !shared->ready; i++) usleep(5000);
  return shared->ready;
}

static void look_on(void *context) { (void)context; }
static void enough(vui_window *w, int32_t n) {
  (void)w; (void)n;
  vui_stop();
}

int main(void) {
  if (!begin()) {
    puts("no X server, or no other program");
    end_all();
    return 1;
  }
  vui_begin();
  vui_window *w = vui_window_open("", 0, 0, 100, 100, 0, 0);
  HOLDS(w->on != &vui_ghosts);
  // After each that goes wrong a good one, which has nothing of it.
#define GIVES(what, bytes) do { shared->does = (what); paste(w); HOLDS(came == (bytes)); } while (0)
#define STILL_FINE() do { GIVES(WHOLE, 5); HOLDS(!strcmp(start, "whole")); } while (0)
  STILL_FINE();
  GIVES(LATIN, 5);
  HOLDS(!strcmp(start, "caf\xc3\xa9"));
  GIVES(PIECES, 3000);
  GIVES(LARGE, -1);
  STILL_FINE();
  GIVES(PIECES_LARGE, -1);
  STILL_FINE();
  GIVES(VANISHES, -1);
  STILL_FINE();
  GIVES(ENDLESS, -1);
  HOLDS(shared->sent <= VUI_PASTE_MOST + 3 * 65536);
  GIVES(PIECES, 3000);
  shared->does = STOPS;
  double took = paste(w);
  HOLDS(came == -1 && took > 1.4);
  GIVES(PIECES, 3000);
  // Once the time is over no more pieces are taken, though the loop goes on.
  shared->does = SLOW;
  took = paste(w);
  long then = shared->sent;
  HOLDS(came == -1 && took > 1.4 && then > 100);
  vui_after(0.4, w, enough, 0);
  vui_run(look_on, NULL);
  HOLDS(shared->sent <= then + 20);
  vui_window_close(w);
  vui_end();
  end_all();
  return wrong;
}
