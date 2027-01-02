// The life of an app on a phone: what the system tells of it goes in, what is to be done comes out, in order. It calls nobody,
// neither the system nor the program, and keeps no text and no window. iOS, Android and the phone in a window all go by it.
#ifndef VUI_LIFE_H
#define VUI_LIFE_H

#include <stdint.h>

#include "../host.h"

// How much of the app the user has. NEW: the system hasn't said yet, and the app is neither paused nor seen.
enum { VUI_LIFE_NEW = -1 }; // or a VUI_HOST_…

// What is told (`kind`). Those of the program make no turn: it is in one.
enum {
  // --- by the system
  VUI_LIFE_SURFACE = 1, // `surface`, `size`, `edges`: one is there, or has another size; a `surface` of NULL: gone
  VUI_LIFE_KEYBOARD,    // x: its height from the bottom edge, y: in how many seconds it gets there
  VUI_LIFE_HOW,         // a: a VUI_HOST_…
  VUI_LIFE_FINGERS,     // some did something
  VUI_LIFE_TYPED,       // a key, or a text
  VUI_LIFE_BACK,        // a: a VUI_TOUCH_… (an END alone is a whole "back"), x: how far, b: from which edge
  VUI_LIFE_LINK,        // one more address came
  VUI_LIFE_MEMORY,      // there is little
  VUI_LIFE_PICTURE,     // one is to be drawn now, asked for or not
  VUI_LIFE_TURN,        // somebody woke the app, or something is due
  VUI_LIFE_END,         // the system ends the app; nothing that comes after it counts
  // --- by the program
  VUI_LIFE_OPENED,      // its window
  VUI_LIFE_CLOSED,
  VUI_LIFE_ASKS,        // for a picture
  VUI_LIFE_TAKES_BACK,  // a: 1 from now on, 0 no longer
  VUI_LIFE_TYPES,       // a: 1 it has a text input, 0 none
  VUI_LIFE_ASKS_KEYBOARD, // the user tapped what they type into: one that they sent away comes back
  VUI_LIFE_WROTE        // the text, the caret or the field is another by the program's doing
};
typedef struct {
  int32_t kind, a, b;
  double x, y;
  const void *surface; // never looked into
  double size[3];      // width, height, scale
  double edges[4];     // covered: top, right, bottom, left
} vui_life_event;

// What is to be done (`what`), in this order.
enum {
  VUI_DO_LET_GO = 1,     // of the surface there was: nothing uses it once this is done
  VUI_DO_TAKE,           // the new one
  VUI_DO_CANCEL_FINGERS, // all that are down
  VUI_DO_TELL_BACK,      // a, b, x: as VUI_LIFE_BACK
  VUI_DO_TELL_FOCUS,     // a
  VUI_DO_TELL_SIZE,      // `size` of the life
  VUI_DO_TELL_COVERED,   // its `covered`; x: in how many seconds the keyboard gets there
  VUI_DO_TELL_PAUSED,    // a
  VUI_DO_TELL_LINKS,     // all that wait
  VUI_DO_TELL_MEMORY,
  VUI_DO_TELL_FINGERS,   // the event's
  VUI_DO_TELL_TYPED,     // the event's
  VUI_DO_TELL_FRAME,
  VUI_DO_TELL_CLOSE,     // the window is lost
  VUI_DO_HIDE_KEYBOARD,
  VUI_DO_TURN,           // the program's
  VUI_DO_REST            // nothing is given to the graphics card from here on
};
typedef struct {
  int32_t what, a, b;
  double x;
} vui_step;
enum { VUI_STEPS = 12 }; // no event makes more

typedef struct {
  // As the system has it.
  int32_t how, ended;
  const void *surface;
  double size[3], edges[4], keyboard;
  int32_t links; // that wait
  // As the program has it.
  int32_t open, asks, takes_back, types, wrote, tapped;
  // As the program was told. `sized`: it knows a size.
  int32_t paused, focused, sized;
  double told_size[3], covered[5]; // top, right, bottom, left, the keyboard
  // The user's "back" on its way: nobody's, the program's, the keyboard's, or one that it didn't take.
  int32_t back;
  // The user sent the keyboard away: it isn't asked for again before the next text input, or a tap on this one. `going`: "back" did, and
  // the system hasn't said yet that it is gone.
  int32_t away, going;
} vui_life;

void vui_life_begin(vui_life *l);
// Gives how many steps there are. The life is as it is after them already, so a step may lead to the next event.
int32_t vui_life_told(vui_life *l, const vui_life_event *e, vui_step steps[VUI_STEPS]);

// What the system's view has to know after each event: VUI_WANTS_… as bits. That of the text and that of a tap are told once.
int32_t vui_life_wants(vui_life *l);
int32_t vui_life_draws(const vui_life *l); // a picture can be seen, and the card may be given something

#endif
