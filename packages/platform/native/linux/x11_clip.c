// The clipboard on X11: the selection CLIPBOARD, held and asked for by a window of its own that nobody sees.
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <dlfcn.h>
#include <stdlib.h>
#include <string.h>

#include "linux.h"
#include "x11.h"

#define FUNCTIONS(X) \
  X(XInternAtom) X(XCreateSimpleWindow) X(XSelectInput) X(XSetSelectionOwner) X(XGetSelectionOwner) X(XConvertSelection) \
  X(XChangeProperty) X(XGetWindowProperty) X(XDeleteProperty) X(XSendEvent) X(XExtendedMaxRequestSize) \
  X(XMaxRequestSize) X(XFlush) X(XFree)
#define DEFINE(name) static __typeof__(name) *x_##name;
FUNCTIONS(DEFINE)

static Display *display;
static Window courier;
static Time now; // of the last input: who copied last wins by it
enum { CLIPBOARD, TARGETS, UTF8, PLAIN, PLAIN_UTF8, TEXT, INCR, TIMESTAMP, ATOMS };
static Atom atoms[ATOMS];
static Time since; // we have it
// Where a text is put for us: another place each time, as one that was given up may still come.
enum { PLACES = 4 };
static Atom places[PLACES], place;

void vui_x11_clip_start(Display *d, Window root) {
  void *lib = dlopen("libX11.so.6", RTLD_NOW | RTLD_LOCAL);
  int ok = lib != NULL;
#define FIND(name) ok = ok && (*(void **)&x_##name = dlsym(lib, #name)) != NULL;
  FUNCTIONS(FIND)
  if (!ok) return;
  display = d;
  courier = x_XCreateSimpleWindow(display, root, -9, -9, 1, 1, 0, 0, 0);
  x_XSelectInput(display, courier, PropertyChangeMask);
  static const char *const names[ATOMS] = {"CLIPBOARD", "TARGETS", "UTF8_STRING", "text/plain", "text/plain;charset=utf-8",
                                           "TEXT", "INCR", "TIMESTAMP"};
  for (int i = 0; i < ATOMS; i++) atoms[i] = x_XInternAtom(display, names[i], False);
  static const char *const at[PLACES] = {"VELVET_CLIPBOARD", "VELVET_CLIPBOARD_1", "VELVET_CLIPBOARD_2", "VELVET_CLIPBOARD_3"};
  for (int i = 0; i < PLACES; i++) places[i] = x_XInternAtom(display, at[i], False);
}
void vui_x11_clip_input(Time t) { now = t; }
void vui_x11_clip_set(const char *text) {
  if (!courier) return;
  vui_clip_keep(text);
  since = now;
  x_XSetSelectionOwner(display, atoms[CLIPBOARD], courier, now);
  if (x_XGetSelectionOwner(display, atoms[CLIPBOARD]) != courier) vui_clip_keep(NULL);
}

static void give(const XSelectionRequestEvent *r) {
  XSelectionEvent answer = {.type = SelectionNotify, .requestor = r->requestor, .selection = r->selection,
                            .target = r->target, .time = r->time,
                            .property = r->property ? r->property : r->target}; // an old program names none
  const char *text = vui_clip_mine();
  long most = x_XExtendedMaxRequestSize(display);
  most = 4 * (most ? most : x_XMaxRequestSize(display)) - 100;
  if (r->target == atoms[TARGETS]) {
    Atom all[] = {atoms[TARGETS], atoms[TIMESTAMP], atoms[UTF8], atoms[PLAIN_UTF8], atoms[PLAIN], atoms[TEXT]};
    x_XChangeProperty(display, r->requestor, answer.property, XA_ATOM, 32, PropModeReplace, (unsigned char *)all, 6);
  } else if (r->target == atoms[TIMESTAMP]) {
    x_XChangeProperty(display, r->requestor, answer.property, XA_INTEGER, 32, PropModeReplace, (unsigned char *)&since, 1);
  } else if (text && (long)strlen(text) <= most && (r->target == atoms[UTF8] || r->target == atoms[PLAIN_UTF8] ||
                                                    r->target == atoms[PLAIN] || r->target == atoms[TEXT])) {
    x_XChangeProperty(display, r->requestor, answer.property, r->target == atoms[TEXT] ? atoms[UTF8] : r->target, 8,
                      PropModeReplace, (const unsigned char *)text, (int)strlen(text));
  } else {
    answer.property = None;
  }
  x_XSendEvent(display, r->requestor, False, 0, (XEvent *)&answer);
}

// --- Taking it. A long text comes in pieces, each once we took away the one before.

static char *got;
static size_t length, room;
static int in_pieces, taking, turn;
static Time asked_at;
static void forget(void) {
  free(got);
  got = NULL;
  length = room = 0;
  taking = in_pieces = 0;
}
static void end(const char *text) {
  if (taking) vui_told_clipboard(&vui_x11.windows, text);
  forget();
}
// Reads the property and takes it away. -1: there is none, or too much; else how many bytes it had.
static long take_piece(void) {
  Atom type;
  int format;
  unsigned long n = 0, rest = 0;
  unsigned char *data = NULL;
  long at = 0, all = -1;
  do {
    if (x_XGetWindowProperty(display, courier, place, at / 4, 1 << 18, False, AnyPropertyType, &type, &format, &n,
                             &rest, &data)) return -1;
    if (type == None) return -1;
    // As much again for what isn't there yet.
    size_t needed = length + 2 * (n + rest) + 1;
    char *larger = needed > room && length + n + rest <= VUI_PASTE_MOST ? realloc(got, 2 * needed) : got;
    if (length + n + rest > VUI_PASTE_MOST || !larger) {
      x_XFree(data);
      return -1;
    }
    got = larger;
    if (needed > room) room = 2 * needed;
    if (type == atoms[INCR]) {
      in_pieces = 1;
      n = rest = 0;
    }
    all = at += (long)n;
    if (format == 8 && n) {
      // Latin 1, from a program older than UTF-8, becomes two bytes at most.
      for (unsigned long i = 0; i < n; i++) {
        if (type == XA_STRING && data[i] >= 0x80) got[length++] = (char)(0xC0 | data[i] >> 6), data[i] &= 0xBF;
        got[length++] = (char)data[i];
      }
    }
    x_XFree(data);
    data = NULL;
  } while (rest);
  x_XDeleteProperty(display, courier, place);
  got[length] = 0;
  return all;
}
void vui_x11_clip_ask(vui_window *w) {
  if (vui_clip_answer_mine(w)) return;
  if (!courier || x_XGetSelectionOwner(display, atoms[CLIPBOARD]) == None) {
    vui_told_clipboard(w->on, NULL);
    return;
  }
  forget(); // one that nobody finished
  taking = 1;
  asked_at = now;
  place = places[turn = (turn + 1) % PLACES];
  x_XDeleteProperty(display, courier, place);
  x_XConvertSelection(display, atoms[CLIPBOARD], atoms[UTF8], place, courier, now);
  x_XFlush(display);
}

void vui_x11_clip_over(void) { forget(); }

int vui_x11_clip_event(XEvent *e) {
  if (!courier || e->xany.window != courier) return 0;
  switch (e->type) {
    case SelectionRequest: give(&e->xselectionrequest); break;
    case SelectionClear: vui_clip_keep(NULL); break;
    case SelectionNotify:
      if (!taking || e->xselection.time != asked_at) break;
      if (e->xselection.property == None) {
        if (e->xselection.target == XA_STRING) end(NULL);
        else x_XConvertSelection(display, atoms[CLIPBOARD], XA_STRING, place, courier, asked_at);
        break;
      }
      if (take_piece() < 0) end(NULL);
      else if (!in_pieces) end(got);
      break;
    case PropertyNotify:
      if (!in_pieces || e->xproperty.atom != place || e->xproperty.state != PropertyNewValue) break;
      long bytes = take_piece();
      if (bytes < 0) end(NULL);
      if (bytes == 0) end(got); // an empty piece is the last
      break;
    default: break;
  }
  return 1;
}
