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
static Atom places[PLACES];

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

void vui_x11_haul_stop(struct vui_x11_haul *h) {
  free(h->got);
  h->got = NULL;
  h->length = h->room = 0;
  h->taking = h->in_pieces = 0;
}
static void end(struct vui_x11_haul *h, const char *text) {
  if (h->taking) h->done(text);
  vui_x11_haul_stop(h);
}
// Reads the property and takes it away. -1: there is none, or too much; else how many bytes it had.
static long take_piece(struct vui_x11_haul *h) {
  Atom type;
  int format;
  unsigned long n = 0, rest = 0;
  unsigned char *data = NULL;
  long at = 0, all = -1;
  do {
    if (x_XGetWindowProperty(display, h->into, h->place, at / 4, 1 << 18, False, AnyPropertyType, &type, &format, &n,
                             &rest, &data)) return -1;
    if (type == None) return -1;
    // As much again for what isn't there yet.
    size_t needed = h->length + 2 * (n + rest) + 1;
    int too_much = h->length + n + rest > VUI_PASTE_MOST;
    char *larger = needed > h->room && !too_much ? realloc(h->got, 2 * needed) : h->got;
    if (too_much || !larger) {
      x_XFree(data);
      return -1;
    }
    h->got = larger;
    if (needed > h->room) h->room = 2 * needed;
    if (type == atoms[INCR]) {
      h->in_pieces = 1;
      n = rest = 0;
    }
    all = at += (long)n;
    if (format == 8 && n) {
      // Latin 1, from a program older than UTF-8, becomes two bytes at most.
      for (unsigned long i = 0; i < n; i++) {
        if (type == XA_STRING && data[i] >= 0x80) h->got[h->length++] = (char)(0xC0 | data[i] >> 6), data[i] &= 0xBF;
        h->got[h->length++] = (char)data[i];
      }
    }
    x_XFree(data);
    data = NULL;
  } while (rest);
  x_XDeleteProperty(display, h->into, h->place);
  h->got[h->length] = 0;
  return all;
}
void vui_x11_haul_ask(struct vui_x11_haul *h) {
  vui_x11_haul_stop(h); // one that nobody finished
  h->taking = 1;
  x_XDeleteProperty(display, h->into, h->place);
  x_XConvertSelection(display, h->selection, h->kind, h->place, h->into, h->at);
  x_XFlush(display);
}
int vui_x11_haul_event(struct vui_x11_haul *h, XEvent *e) {
  if (e->type == SelectionNotify && e->xselection.selection == h->selection) {
    if (!h->taking || e->xselection.time != h->at) return 1;
    if (e->xselection.property == None) {
      if (e->xselection.target == h->other_kind || !h->other_kind) end(h, NULL);
      else x_XConvertSelection(display, h->selection, h->other_kind, h->place, h->into, h->at);
      return 1;
    }
    if (take_piece(h) < 0) end(h, NULL);
    else if (!h->in_pieces) end(h, h->got);
    return 1;
  }
  if (e->type != PropertyNotify || e->xproperty.atom != h->place) return 0;
  if (!h->in_pieces || e->xproperty.state != PropertyNewValue) return 1;
  long bytes = take_piece(h);
  if (bytes < 0) end(h, NULL);
  if (bytes == 0) end(h, h->got); // an empty piece is the last
  return 1;
}

static void pasted(const char *text) { vui_told_clipboard(&vui_x11.windows, text); }
static struct vui_x11_haul paste = {.done = pasted, .other_kind = XA_STRING};
void vui_x11_clip_ask(vui_window *w) {
  static int turn;
  if (vui_clip_answer_mine(w)) return;
  if (!courier || x_XGetSelectionOwner(display, atoms[CLIPBOARD]) == None) {
    vui_told_clipboard(w->on, NULL);
    return;
  }
  paste.into = courier;
  paste.place = places[turn = (turn + 1) % PLACES];
  paste.selection = atoms[CLIPBOARD];
  paste.kind = atoms[UTF8];
  paste.at = now;
  vui_x11_haul_ask(&paste);
}

void vui_x11_clip_over(void) { vui_x11_haul_stop(&paste); }

int vui_x11_clip_event(XEvent *e) {
  if (!courier || e->xany.window != courier) return 0;
  if (e->type == SelectionRequest) give(&e->xselectionrequest);
  else if (e->type == SelectionClear) vui_clip_keep(NULL);
  else vui_x11_haul_event(&paste, e);
  return 1;
}
