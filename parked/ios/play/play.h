// What the small program heard last, and what tour.m has it do.
#ifndef PLAY_H
#define PLAY_H

#include "../../../packages/platform/native/host.h"

typedef struct {
  double width, height, edges[4], keyboard, picture_time, interval;
  long pictures, turns, fingers;
  int front, focused, memory, linked, nested, moving, most, heights, edits, plain, contrast;
  double scale; // of text, as the program was last told
  int32_t key, edit, kind, secret, lines;
  void (*wake)(void *);
  void *wake_context;
} play_state;
extern play_state play;

void play_say(const char *line);
void play_focus(int on);          // as if the app did it: after it, wake
void play_text(const char *text); // the same: it sets its field's text
const char *play_shown(void);

#endif
