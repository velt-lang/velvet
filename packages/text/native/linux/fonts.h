// Faces by number, between the files of this folder.
#ifndef VTEXT_LINUX_FONTS_H
#define VTEXT_LINUX_FONTS_H

#include "../system.h"
#include "libs.h"

// HarfBuzz counts in this many parts of a font's design unit.
enum { VT_FINE = 64 };

typedef struct vt_face {
  char *key; // the file, the font in it, its place on each axis and what is made up: what tells faces apart
  FT_Face draws;
  hb_font_t *shapes;
  double unit;       // points for one of `shapes`' numbers at a size of 1
  bool bold, slanted; // made up here
  int32_t weight, italic; // as asked for: what it lacks comes from a face like that
  const char *kind;  // the generic family that is nearest: "sans-serif", "serif" or "monospace"
  int32_t blank;     // its space
} vt_face;

FT_Library vt_freetype(void);
// The face of that number, or the one of "" where there is none; NULL when nothing can be drawn.
const vt_face *vt_face_at(int32_t number);
bool vt_has(const vt_face *f, uint32_t character);
// The system's emoji font if it has the character, or -1.
int32_t vt_emoji_face(uint32_t character);
// The face for a grapheme that `face` lacks, or -1. `plain`: one in colour only if no other has it.
int32_t vt_face_for(int32_t face, const uint32_t *characters, int32_t count, bool plain, const char *language);

#endif
