// The life of an app on a phone (native/common/life.c): each order of events by name that a phone is known to bring, and many by chance,
// of which every step is held against what an app may be told. It says nothing when all is well. tests/chosen.test.velt builds it.
#include "../native/common/life.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../native/vui.h"

static const char *const NAMES[] = {"", "let go", "take", "cancel", "back", "focus", "size", "covered", "paused", "links", "memory",
                                    "fingers", "typed", "frame", "close", "hide", "turn", "rest"};
static int failed;
static vui_life life;
static char said[1024];

// Tells one event, and gives the steps in words.
static const char *tell(vui_life_event e) {
  vui_step steps[VUI_STEPS];
  int32_t n = vui_life_told(&life, &e, steps);
  size_t at = 0;
  said[0] = 0;
  for (int32_t i = 0; i < n; i++) {
    int32_t what = steps[i].what;
    at += (size_t)snprintf(said + at, sizeof said - at, "%s%s", i ? ", " : "", NAMES[what]);
    if (what == VUI_DO_TELL_SIZE) at += (size_t)snprintf(said + at, sizeof said - at, " %gx%g", life.size[0], life.size[1]);
    if (what == VUI_DO_TELL_COVERED) {
      const double *c = life.covered;
      at += (size_t)snprintf(said + at, sizeof said - at, " %g %g %g %g %g in %g", c[0], c[1], c[2], c[3], c[4], steps[i].x);
    }
    if (what == VUI_DO_TELL_PAUSED || what == VUI_DO_TELL_FOCUS || what == VUI_DO_TELL_BACK)
      at += (size_t)snprintf(said + at, sizeof said - at, " %d", steps[i].a);
  }
  return said;
}
static void is(int line, const char *got, const char *wanted) {
  if (!strcmp(got, wanted)) return;
  printf("FAILED line %d: \"%s\", not \"%s\"\n", line, got, wanted);
  failed = 1;
}
#define IS(got, wanted) is(__LINE__, got, wanted)
#define OK(claim) if (!(claim)) failed = printf("FAILED line %d: %s\n", __LINE__, #claim)

static const int one, two; // only their addresses count
static const char *kind(int32_t k) { return tell((vui_life_event){.kind = k}); }
static const char *set(int32_t k, int32_t a) { return tell((vui_life_event){.kind = k, .a = a}); }
static const char *how(int32_t h) { return set(VUI_LIFE_HOW, h); }
static const char *surface(const void *s, double w, double h, double top, double bottom) {
  return tell((vui_life_event){.kind = VUI_LIFE_SURFACE, .surface = s, .size = {w, h, 3}, .edges = {top, 0, bottom, 0}});
}
static const char *gone(void) { return surface(NULL, 0, 0, 0, 0); }
static const char *keys(double height, double seconds) { return tell((vui_life_event){.kind = VUI_LIFE_KEYBOARD, .x = height, .y = seconds}); }
static const char *back(int32_t what) { return set(VUI_LIFE_BACK, what); }

// An app in front with a picture on its screen.
static void begin(void) {
  vui_life_begin(&life);
  surface(&one, 400, 800, 50, 30);
  kind(VUI_LIFE_OPENED);
  how(VUI_HOST_FRONT);
  kind(VUI_LIFE_PICTURE);
}

static void by_name(void) {
  // --- It starts.
  vui_life_begin(&life);
  IS(kind(VUI_LIFE_LINK), "");
  IS(surface(&one, 400, 800, 50, 30), "take");
  IS(kind(VUI_LIFE_OPENED), "size 400x800, covered 50 0 30 0 0 in 0");
  OK(!vui_life_wants(&life)); // not before the system says that it is seen
  IS(how(VUI_HOST_SEEN), "links, turn");
  OK(vui_life_wants(&life) == VUI_WANTS_PICTURE);
  IS(how(VUI_HOST_FRONT), "focus 1, turn");
  IS(kind(VUI_LIFE_PICTURE), "frame, turn");
  OK(!vui_life_wants(&life));
  IS(kind(VUI_LIFE_PICTURE), "frame, turn"); // the system must have one, asked for or not
  // A link alone, and before the surface.
  vui_life_begin(&life);
  IS(kind(VUI_LIFE_LINK), "");
  IS(how(VUI_HOST_FRONT), "");
  IS(kind(VUI_LIFE_OPENED), "focus 1, links");
  IS(kind(VUI_LIFE_PICTURE), "");
  IS(surface(&one, 400, 800, 0, 0), "take, size 400x800, frame, turn");
  // --- Another app comes to the front. Surface gone and behind: in either order, and twice.
  begin();
  IS(how(VUI_HOST_SEEN), "cancel, focus 0, turn");
  IS(how(VUI_HOST_BEHIND), "cancel, paused 1, turn, rest");
  IS(how(VUI_HOST_BEHIND), "");
  IS(gone(), "let go");
  IS(gone(), "");
  kind(VUI_LIFE_ASKS);
  OK(!vui_life_wants(&life) && !vui_life_draws(&life));
  IS(kind(VUI_LIFE_PICTURE), "");
  IS(how(VUI_HOST_SEEN), "paused 0, turn");
  OK(!vui_life_wants(&life));
  IS(surface(&two, 400, 800, 50, 30), "take, frame, turn");
  OK(!vui_life_wants(&life));
  begin();
  IS(gone(), "let go");
  IS(gone(), "");
  OK(!vui_life_draws(&life));
  IS(how(VUI_HOST_BEHIND), "cancel, focus 0, paused 1, turn, rest");
  IS(surface(&two, 400, 800, 50, 30), "take"); // and there again while behind
  OK(!vui_life_draws(&life));
  IS(how(VUI_HOST_FRONT), "paused 0, focus 1, turn");
  OK(vui_life_wants(&life) == VUI_WANTS_PICTURE);
  // --- Turned, in front: one layout. And while it is stopped: nothing until it is back, then one.
  begin();
  IS(surface(&one, 800, 400, 0, 20), "size 800x400, covered 0 0 20 0 0 in 0, frame, turn");
  IS(surface(&one, 800, 400, 0, 20), "");
  IS(surface(&one, 800, 400, 5, 20), "covered 5 0 20 0 0 in 0, turn"); // a late edge
  IS(surface(&two, 800, 400, 5, 20), "let go, take, frame, turn");
  how(VUI_HOST_BEHIND);
  IS(surface(&two, 400, 800, 50, 30), "");
  IS(surface(&two, 800, 400, 0, 20), "");
  IS(surface(&two, 400, 800, 50, 30), "");
  IS(kind(VUI_LIFE_LINK), "");
  IS(how(VUI_HOST_FRONT), "size 400x800, covered 50 0 30 0 0 in 0, paused 0, focus 1, links, turn");
  // --- The keyboard.
  begin();
  kind(VUI_LIFE_ASKS);
  set(VUI_LIFE_TYPES, 1);
  OK(vui_life_wants(&life) == (VUI_WANTS_KEYBOARD | VUI_WANTS_PICTURE));
  IS(keys(300, 0.25), "covered 50 0 30 0 300 in 0.25, turn");
  // "Back" sends it away, and the app hears nothing of that; the next one is the app's.
  set(VUI_LIFE_TAKES_BACK, 1);
  IS(back(VUI_TOUCH_END), "hide, turn");
  OK(vui_life_wants(&life) == (VUI_WANTS_BACK | VUI_WANTS_PICTURE));
  IS(back(VUI_TOUCH_END), "back 3, turn");
  IS(keys(0, 0.2), "covered 50 0 30 0 0 in 0.2, turn");
  set(VUI_LIFE_TYPES, 1); // the caret moved
  OK(!(vui_life_wants(&life) & VUI_WANTS_KEYBOARD));
  set(VUI_LIFE_TYPES, 0);
  set(VUI_LIFE_TYPES, 1);
  OK(vui_life_wants(&life) & VUI_WANTS_KEYBOARD);
  // A tap on what has the text input already brings it back, also while it is still on its way down.
  keys(300, 0);
  back(VUI_TOUCH_END);
  OK(!(vui_life_wants(&life) & VUI_WANTS_KEYBOARD));
  set(VUI_LIFE_ASKS_KEYBOARD, 0);
  OK(vui_life_wants(&life) & VUI_WANTS_KEYBOARD);
  keys(0, 0.2);
  OK(vui_life_wants(&life) & VUI_WANTS_KEYBOARD);
  // One that went before its height was told leaves no trace: the tap says so itself, once, whatever was wanted before.
  keys(0, 0);
  OK(!(vui_life_wants(&life) & VUI_WANTS_KEYBOARD_ANEW));
  IS(back(VUI_TOUCH_END), "back 3, turn");
  set(VUI_LIFE_ASKS_KEYBOARD, 0);
  OK((vui_life_wants(&life) & (VUI_WANTS_KEYBOARD | VUI_WANTS_KEYBOARD_ANEW)) == (VUI_WANTS_KEYBOARD | VUI_WANTS_KEYBOARD_ANEW));
  OK((vui_life_wants(&life) & (VUI_WANTS_KEYBOARD | VUI_WANTS_KEYBOARD_ANEW)) == VUI_WANTS_KEYBOARD);
  // (Without a text input it brings nothing.)
  set(VUI_LIFE_TYPES, 0);
  set(VUI_LIFE_ASKS_KEYBOARD, 0);
  OK(!(vui_life_wants(&life) & (VUI_WANTS_KEYBOARD | VUI_WANTS_KEYBOARD_ANEW)));
  set(VUI_LIFE_TYPES, 1);
  // The user sends it away by its own key. With a finger on the way "back" it goes when that is done, not when it is broken off.
  keys(300, 0);
  keys(0, 0);
  OK(!(vui_life_wants(&life) & VUI_WANTS_KEYBOARD));
  set(VUI_LIFE_TYPES, 0);
  set(VUI_LIFE_TYPES, 1);
  keys(300, 0);
  IS(back(VUI_TOUCH_BEGIN), "");
  IS(back(VUI_TOUCH_CANCEL), "");
  IS(back(VUI_TOUCH_BEGIN), "");
  IS(back(VUI_TOUCH_MOVE), "");
  IS(back(VUI_TOUCH_END), "hide, turn");
  // No higher than the window is.
  IS(keys(5000, 0), "covered 50 0 30 0 800 in 0, turn");
  // --- "Back", and what breaks it off.
  begin();
  IS(back(VUI_TOUCH_END), "");
  set(VUI_LIFE_TAKES_BACK, 1);
  IS(back(VUI_TOUCH_MOVE), "");
  IS(back(VUI_TOUCH_BEGIN), "back 1, turn");
  set(VUI_LIFE_TAKES_BACK, 0);
  IS(back(VUI_TOUCH_MOVE), "back 2, turn");
  IS(back(VUI_TOUCH_BEGIN), "back 4, turn"); // the system forgot its end, and another isn't taken
  IS(back(VUI_TOUCH_END), "");
  set(VUI_LIFE_TAKES_BACK, 1);
  back(VUI_TOUCH_BEGIN);
  IS(how(VUI_HOST_SEEN), "cancel, back 4, focus 0, turn");
  IS(back(VUI_TOUCH_END), "");
  IS(back(VUI_TOUCH_END), "");
  // (Nor when the app is in front again before the finger is up.)
  how(VUI_HOST_FRONT);
  back(VUI_TOUCH_BEGIN);
  how(VUI_HOST_SEEN);
  how(VUI_HOST_FRONT);
  IS(back(VUI_TOUCH_END), "");
  IS(back(VUI_TOUCH_END), "back 3, turn");
  // What the screen shows after a while is unknown, though the surface is the one it was.
  how(VUI_HOST_BEHIND);
  how(VUI_HOST_FRONT);
  OK(vui_life_wants(&life) & VUI_WANTS_PICTURE);
  how(VUI_HOST_SEEN);
  // --- Fingers and keys while another has the input; memory at any time.
  IS(kind(VUI_LIFE_FINGERS), "fingers, turn");
  IS(kind(VUI_LIFE_TYPED), "");
  how(VUI_HOST_BEHIND);
  IS(kind(VUI_LIFE_FINGERS), "");
  IS(kind(VUI_LIFE_MEMORY), "memory, turn");
  IS(kind(VUI_LIFE_TURN), "turn");
  // --- The text is told of once.
  begin();
  kind(VUI_LIFE_WROTE);
  OK(vui_life_wants(&life) == VUI_WANTS_TEXT && !vui_life_wants(&life));
  // --- The end, and a new one in the same process.
  IS(kind(VUI_LIFE_END), "cancel, focus 0, paused 1, close, turn, rest, let go");
  IS(how(VUI_HOST_FRONT), "");
  IS(kind(VUI_LIFE_END), "");
  vui_life_begin(&life);
  IS(surface(&one, 400, 800, 50, 30), "take");
  IS(kind(VUI_LIFE_OPENED), "size 400x800, covered 50 0 30 0 0 in 0");
  // A second window after the first.
  kind(VUI_LIFE_CLOSED);
  IS(how(VUI_HOST_FRONT), "");
  IS(kind(VUI_LIFE_OPENED), "size 400x800, covered 50 0 30 0 0 in 0, focus 1");
}

static uint32_t seed;
static uint32_t dice(uint32_t n) {
  seed = seed * 1664525u + 1013904223u;
  return (seed >> 8) % n;
}
// What the app was told so far, and what the system did.
static struct {
  int paused, focused, back, held, rested, links, told, ended;
  double size[3], covered[5];
} app;
#define HOLDS(claim) \
  if (!(claim)) return printf("FAILED by chance, seed %u, event %d, step %d %s: %s\n", first, e.kind, i, NAMES[s.what], #claim)
static int by_chance(uint32_t first) {
  seed = first;
  vui_life_begin(&life);
  memset(&app, 0, sizeof app);
  for (int n = 0; n < 400; n++) {
    vui_life_event e = {.kind = 1 + (int32_t)dice(VUI_LIFE_WROTE)};
    if (e.kind == VUI_LIFE_END && dice(50)) continue;
    if (e.kind == VUI_LIFE_CLOSED && dice(20)) continue;
    if ((e.kind == VUI_LIFE_OPENED) == life.open && (e.kind == VUI_LIFE_OPENED || e.kind == VUI_LIFE_CLOSED)) continue;
    e.a = (int32_t)dice(2);
    if (e.kind == VUI_LIFE_HOW) e.a = (int32_t)dice(3);
    if (e.kind == VUI_LIFE_BACK) e.a = 1 + (int32_t)dice(4);
    if (e.kind == VUI_LIFE_KEYBOARD) e.x = dice(3) * 200 - 1.0, e.y = dice(3) - 1.0;
    if (e.kind == VUI_LIFE_SURFACE && dice(3)) {
      e.surface = dice(3) ? (const void *)&one : &two;
      e.size[dice(2)] = 800, e.size[0] += 100, e.size[1] += 100, e.size[2] = 2;
      e.edges[dice(4)] = dice(4) * 50 - 50.0;
    }
    int open = life.open, was = life.how;
    const void *had = life.surface;
    vui_step steps[VUI_STEPS + 1] = {0};
    int32_t many = vui_life_told(&life, &e, steps), turned = 0, lost = 0;
    if (e.kind == VUI_LIFE_LINK && !app.ended) app.links++;
    if (e.kind == VUI_LIFE_CLOSED) app.paused = app.focused = app.back = 0, memset(app.size, 0, sizeof app.size), memset(app.covered, 0, sizeof app.covered);
    int i = 0;
    vui_step s = {0};
    HOLDS(many <= VUI_STEPS && !steps[VUI_STEPS].what);
    HOLDS(!app.ended || !many);
    for (; i < many; i++) {
      s = steps[i];
      // In the order of their numbers, but that "back" and the keyboard are done last, and a surface goes last at the end.
      HOLDS(!turned || s.what == VUI_DO_REST || s.what == VUI_DO_LET_GO);
      HOLDS(s.what == VUI_DO_LET_GO || s.what == VUI_DO_TAKE || s.what >= VUI_DO_TURN || open || e.kind == VUI_LIFE_OPENED);
      HOLDS(e.kind < VUI_LIFE_OPENED || s.what != VUI_DO_TURN);
      switch (s.what) {
        case VUI_DO_LET_GO:
          HOLDS(app.held);
          app.held = 0, lost = 1;
          break;
        case VUI_DO_TAKE:
          HOLDS(!app.held && life.surface);
          app.held = 1;
          break;
        case VUI_DO_TELL_BACK:
          HOLDS(s.a == VUI_TOUCH_BEGIN ? !app.back && app.focused : app.back || (s.a == VUI_TOUCH_END && app.focused));
          app.back = s.a == VUI_TOUCH_BEGIN || s.a == VUI_TOUCH_MOVE;
          break;
        case VUI_DO_TELL_FOCUS:
          HOLDS(s.a != app.focused && !app.paused && !app.back && s.a == (life.how == VUI_HOST_FRONT));
          app.focused = s.a;
          break;
        case VUI_DO_TELL_SIZE:
          HOLDS(memcmp(app.size, life.size, sizeof app.size) && life.how != VUI_HOST_BEHIND);
          memcpy(app.size, life.size, sizeof app.size);
          break;
        case VUI_DO_TELL_COVERED:
          HOLDS(memcmp(app.covered, life.covered, sizeof app.covered) && life.how != VUI_HOST_BEHIND && s.x >= 0);
          memcpy(app.covered, life.covered, sizeof app.covered);
          HOLDS(app.covered[4] >= 0 && app.covered[4] <= app.size[1] && app.covered[0] >= 0 && app.covered[1] <= app.size[0]);
          break;
        case VUI_DO_TELL_PAUSED:
          HOLDS(s.a != app.paused && !app.focused && !app.back && s.a == (life.how == VUI_HOST_BEHIND));
          app.paused = s.a;
          break;
        case VUI_DO_TELL_LINKS:
          HOLDS(app.links > app.told && !app.paused);
          app.told = app.links;
          break;
        case VUI_DO_TELL_FINGERS:
          HOLDS(!app.paused && life.how >= VUI_HOST_SEEN);
          break;
        case VUI_DO_TELL_TYPED:
        case VUI_DO_HIDE_KEYBOARD:
          HOLDS(app.focused);
          break;
        case VUI_DO_TELL_FRAME:
          HOLDS(app.held && !app.paused && (e.kind == VUI_LIFE_PICTURE || e.kind == VUI_LIFE_SURFACE) && life.how >= VUI_HOST_SEEN);
          break;
        case VUI_DO_TURN:
          HOLDS(!turned);
          turned = 1;
          break;
        case VUI_DO_REST:
          HOLDS(life.how == VUI_HOST_BEHIND && !vui_life_draws(&life));
          break;
      }
    }
    i = 0, s = (vui_step){0};
    app.ended |= e.kind == VUI_LIFE_END;
    if (app.ended) continue;
    // What is so afterwards, whatever came.
    HOLDS(app.held == !!life.surface && lost == (had && had != life.surface));
    HOLDS((was != VUI_HOST_BEHIND && life.how == VUI_HOST_BEHIND) == (many && steps[many - 1].what == VUI_DO_REST));
    HOLDS(turned || e.kind >= VUI_LIFE_OPENED || !many || steps[many - 1].what < VUI_DO_CANCEL_FINGERS || steps[many - 1].what == VUI_DO_REST);
    if (!life.open) continue;
    HOLDS(app.paused == (life.how == VUI_HOST_BEHIND) && app.focused == (life.how == VUI_HOST_FRONT));
    if (life.how == VUI_HOST_BEHIND) continue;
    HOLDS(!life.size[0] || !memcmp(app.size, life.size, sizeof app.size));
    HOLDS(life.how == VUI_LIFE_NEW || app.links == app.told);
    int32_t wants = vui_life_wants(&life);
    HOLDS(!(wants & VUI_WANTS_PICTURE) || (vui_life_draws(&life) && life.asks));
    HOLDS(!(wants & (VUI_WANTS_KEYBOARD | VUI_WANTS_KEYBOARD_ANEW | VUI_WANTS_BACK)) || app.focused);
  }
  return 0;
}

int main(void) {
  by_name();
  for (uint32_t i = 0; i < 5000 && !failed; i++) failed = by_chance(i) != 0;
  return failed != 0;
}
