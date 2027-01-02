// What a phone tells of an app and its windows: paused, short of memory, what covers them, "back" and links. Every platform's.
#include "phone.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "touch.h"

// A window has one once something here is said of it, and on a desktop that is never: then this takes no memory.
typedef struct phone {
  struct phone *next;
  vui_window *w;
  int32_t paused, takes_back, kind, flags, asks;
  int32_t going; // a "back" that it takes is on its way
  double covered[5];
} phone;
static phone *phones;

static phone *known(const vui_window *w) {
  phone *p = phones;
  while (p && p->w != w) p = p->next;
  return p;
}
static phone *of(vui_window *w) {
  phone *p = known(w);
  if (p) return p;
  p = calloc(1, sizeof *p);
  if (!p) abort();
  *p = (phone){.next = phones, .w = w};
  return phones = p;
}
void vui_phone_forget(vui_window *w) {
  for (phone **at = &phones; *at; at = &(*at)->next) {
    phone *p = *at;
    if (p->w != w) continue;
    *at = p->next;
    free(p);
    return;
  }
}

static void tell(vui_event e) {
  vui_push(e);
  vui_wake(NULL);
}

// An app may fail before its host is there to hear of it, as its program begins first: that one waits here.
static void (*fails_by)(const char *message);
static char fell_early[512];
static int early;
void vui_fails_by(void (*tell_it)(const char *message)) {
  fails_by = tell_it;
  if (!fails_by || !early) return;
  early = 0;
  fails_by(fell_early);
}
const char *vui_test_failed(void) {
  if (!early) return "";
  early = 0;
  return fell_early;
}
void vui_failed(const char *message) {
  if (fails_by) fails_by(message ? message : "");
  else if (!early) early = 1, snprintf(fell_early, sizeof fell_early, "%s", message ? message : "");
}

int vui_is_paused(const vui_window *w) {
  const phone *p = known(w);
  return p && p->paused;
}
void vui_told_paused(vui_window *w, int32_t on) {
  if (!on == !vui_is_paused(w)) return;
  if (on) vui_touch_cancel(w);
  of(w)->paused = !!on;
  vui_os_paused(w);
  tell((vui_event){.kind = VUI_PAUSED, .a = !!on, .window = w});
  // What it asked for meanwhile never came, and nobody knows what is left of its last picture.
  if (!on) tell((vui_event){.kind = VUI_FRAME, .x = vui_now(), .y = 1 / 60.0, .window = w});
}

void vui_told_memory(vui_window *w) { tell((vui_event){.kind = VUI_MEMORY, .window = w}); }

void vui_window_covered(vui_window *w, double all[5]) {
  const phone *p = known(w);
  for (int i = 0; i < 5; i++) all[i] = p ? p->covered[i] : 0;
}
void vui_told_covered(vui_window *w, const double all[5], double seconds) {
  static const double NOTHING[5];
  phone *p = known(w);
  if (!memcmp(all, p ? p->covered : NOTHING, sizeof NOTHING)) return;
  memcpy(of(w)->covered, all, sizeof NOTHING);
  tell((vui_event){.kind = VUI_COVERED, .x = all[0], .y = all[1], .z = all[2], .w = all[3], .at_y = all[4],
                   .at_x = seconds, .window = w});
}

int32_t vui_takes_back(const vui_window *w) {
  const phone *p = known(w);
  return p ? p->takes_back : 0;
}
void vui_window_set_takes_back(vui_window *w, int32_t on) { if (!on != !vui_takes_back(w)) of(w)->takes_back = !!on; }
int32_t vui_told_back(vui_window *w, int32_t what, double how_far, int32_t edge) {
  phone *p = known(w);
  // One that began is the program's to its end, whatever it takes by then.
  if (!p || !(p->going || (p->takes_back && (what == VUI_TOUCH_BEGIN || what == VUI_TOUCH_END)))) return 0;
  p->going = what == VUI_TOUCH_BEGIN || what == VUI_TOUCH_MOVE;
  tell((vui_event){.kind = VUI_BACK, .a = what, .b = edge, .x = how_far, .window = w});
  return 1;
}

int32_t vui_text_kind(const vui_window *w, int32_t *flags) {
  const phone *p = known(w);
  *flags = p ? p->flags : 0;
  return p ? p->kind : VUI_KIND_TEXT;
}
void vui_window_set_text_kind(vui_window *w, int32_t kind, int32_t flags) {
  int32_t now;
  if (flags & VUI_FIELD_FRESH) flags |= VUI_FIELD_SECRET;
  if (vui_text_kind(w, &now) == kind && now == flags) return;
  phone *p = of(w);
  p->kind = kind;
  p->flags = flags;
}
void vui_window_ask_keyboard(vui_window *w) { of(w)->asks = 1; }
int32_t vui_asked_keyboard(vui_window *w) {
  phone *p = known(w);
  const int32_t asks = p && p->asks;
  if (p) p->asks = 0;
  return asks;
}

// Which copy of the app was packed. A name is a word that a folder could have, and the log has nothing of what was told.
enum { VARIANT_MOST = 64 };
static char variant[VARIANT_MOST + 1];
static int variant_told, variant_wrong;
int32_t vui_is_variant_name(const char *name) {
  size_t n = strlen(name);
  return n > 0 && n <= VARIANT_MOST && strspn(name, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_") == n;
}
const char *vui_app_variant(void) { return variant; }
int32_t vui_app_variant_wrong(void) { return variant_wrong; }
static int32_t on_screen;
int32_t vui_types_on_screen(void) { return on_screen; }
void vui_told_types_on_screen(int32_t on) { on_screen = on != 0; }
void vui_told_variant(const char *name) {
  if (variant_told) {
    fputs("velvet: the packed app's variant was told twice: the first holds\n", stderr);
    return;
  }
  variant_told = 1;
  if (vui_is_variant_name(name)) {
    memcpy(variant, name, strlen(name) + 1);
  } else {
    variant_wrong = 1;
    fputs("velvet: the packed app's variant is no name: the app was packed wrongly\n", stderr);
  }
}

// What the app said yes to. Nobody is asked for what isn't in it, so what can't be kept is nothing.
static char allows[VUI_ALLOWS_MOST + 1];
static int allows_told;
const char *vui_app_allows(void) { return allows_told ? allows : NULL; }
void vui_told_allows(const char *names) {
  size_t n = strlen(names);
  if (allows_told || n > VUI_ALLOWS_MOST || strchr(names, '*')) {
    fprintf(stderr, "velvet: what the packed app said yes to was %s\n", allows_told ? "told twice: the first holds" : "too long or no list: it counts as nothing");
    allows_told = 1;
    return;
  }
  allows_told = 1;
  memcpy(allows, names, n + 1);
}

void vui_told_no_allows(void) {
  if (allows_told) return;
  allows_told = 1;
  if (!strcmp(variant, "dev")) memcpy(allows, "*", 2);
}

// What came before there was a window.
enum { KEPT = 16 };
static char *kept[KEPT];
static int links;

// The program's side reads it as one that came from outside: nothing here says what it is, a log least of all.
void vui_told_link(vui_window *w, const char *url) {
  size_t n = strlen(url);
  if (!n) return;
  if (n > VUI_LINK_MOST || (!w && links == KEPT)) {
    fprintf(stderr, "velvet: a link that opened the app was let go, as %s\n",
            n > VUI_LINK_MOST ? "it is too long" : "too many came before its window");
    return;
  }
  char *text = malloc(n + 1);
  if (!text) return;
  memcpy(text, url, n + 1);
  if (w) tell((vui_event){.kind = VUI_LINK, .text = text, .window = w});
  else kept[links++] = text;
}
void vui_told_links(vui_window *w) {
  for (int i = 0; i < links; i++) tell((vui_event){.kind = VUI_LINK, .text = kept[i], .window = w});
  links = 0;
}

void vui_test_paused(vui_window *w, int32_t on) { vui_told_paused(w, on); }
void vui_test_memory(vui_window *w) { vui_told_memory(w); }
void vui_test_covered(vui_window *w, const double all[5], double seconds) { vui_told_covered(w, all, seconds); }
int32_t vui_test_back(vui_window *w, int32_t what, double how_far, int32_t edge) { return vui_told_back(w, what, how_far, edge); }
void vui_test_link_in(vui_window *w, const char *url) { vui_told_link(w, url); }
void vui_test_variant(const char *name) { vui_told_variant(name); }
void vui_test_allows(const char *names) { vui_told_allows(names); }
void vui_test_no_allows(void) { vui_told_no_allows(); }
void vui_test_types_on_screen(int32_t on) { vui_told_types_on_screen(on); }
int32_t vui_test_asked_keyboard(vui_window *w) { return vui_asked_keyboard(w); }
int32_t vui_test_takes_back(vui_window *w) { return vui_takes_back(w); }
int32_t vui_test_text_kind(vui_window *w) {
  int32_t flags, kind = vui_text_kind(w, &flags);
  return kind | flags << 8;
}
