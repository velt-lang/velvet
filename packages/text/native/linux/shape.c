// system.h's shaping on HarfBuzz. A text is parted once into stretches of one script and one face, and each paragraph has
// its levels; a line is then shaped by itself, and HarfBuzz sees the letters beside it, so that they join.
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "../common.h"
#include "fonts.h"
#include "unicode.h"

typedef struct stretch {
  int32_t start, run, face;
  hb_script_t script;
} stretch;

struct vtext_text {
  const vtext_source *source;
  stretch *parts; // cover the text
  int32_t count, room;
  uint8_t *levels;   // of each unit
  bool *leveled;     // of each paragraph: whether its levels are known
  hb_buffer_t *buffer;
  hb_language_t language;
  vtext_shaped *line; // what is shaped, before it is put in order
  int32_t made, line_room;
};

// --- Parting the text.

static void part(vtext_text *t, int32_t at, int32_t run, int32_t face, hb_script_t script) {
  if (t->count) {
    const stretch *last = &t->parts[t->count - 1];
    if (last->run == run && last->face == face && last->script == script) return;
  }
  if (t->count == t->room) {
    t->room = t->room ? t->room * 2 : 8;
    t->parts = realloc(t->parts, (size_t)t->room * sizeof *t->parts);
  }
  t->parts[t->count++] = (stretch){at, run, face, script};
}

// The script of a character; COMMON for one that has its neighbour's.
static hb_script_t script_of(uint32_t c) {
  if (c < 0x80) return (c | 0x20) >= 'a' && (c | 0x20) <= 'z' ? HB_SCRIPT_LATIN : HB_SCRIPT_COMMON;
  hb_script_t s = hb_unicode_script(hb_unicode_funcs_get_default(), c);
  return s == HB_SCRIPT_INHERITED || s == HB_SCRIPT_UNKNOWN ? HB_SCRIPT_COMMON : s;
}
// The first script from `at` on in the paragraph.
static hb_script_t script_after(const uint16_t *u, int32_t at, int32_t end) {
  for (int32_t next; at < end; at = next) {
    hb_script_t s = script_of(vt_character(u, end, at, &next));
    if (s != HB_SCRIPT_COMMON) return s;
  }
  return HB_SCRIPT_LATIN;
}

// A character without which a grapheme looks the same.
static bool is_quiet(uint32_t c) {
  return c < 0x10000 && (vtext_is_control((uint16_t)c) || vtext_is_space((uint16_t)c) || (c >= 0xFE00 && c <= 0xFE0F) ||
                         c == 0x200C || c == 0x200D);
}
static bool has_all(int32_t face, const uint32_t *all, int32_t count) {
  const vt_face *f = vt_face_at(face);
  uint32_t letter = all[0], both;
  for (int32_t i = 1; i < count; i++) {
    // An accent and its letter in one, as HarfBuzz puts them together: "é" for "e" and U+0301.
    if (hb_unicode_compose(hb_unicode_funcs_get_default(), letter, all[i], &both) && vt_has(f, both)) letter = both;
    else if (!is_quiet(all[i]) && !vt_has(f, all[i])) return false;
  }
  return is_quiet(letter) || vt_has(f, letter);
}
// The script, with those that are written together as one.
static hb_script_t family_of(uint32_t c) {
  hb_script_t s = script_of(c);
  return s == HB_SCRIPT_HIRAGANA || s == HB_SCRIPT_KATAKANA || s == HB_SCRIPT_BOPOMOFO ? HB_SCRIPT_HAN : s;
}
// The face that filled in last: `face` for what `from` lacked of a script.
typedef struct borrowed {
  int32_t from, face;
  hb_script_t script;
} borrowed;

// The face for the grapheme [`from`, `to`).
static int32_t face_for(const vtext_source *s, int32_t face, int32_t from, int32_t to, borrowed *last) {
  enum { MOST = 32 };
  uint32_t all[MOST];
  int32_t count = 0;
  for (int32_t i = from, next; i < to && count < MOST; i = next) all[count++] = vt_character(s->units, to, i, &next);
  // The run's face shows all it has, an emoji too. U+FE0F asks for the system's emoji font first, U+FE0E for any other.
  bool asked = false, plain = false;
  for (int32_t i = 1; i < count; i++) asked = asked || all[i] == 0xFE0F, plain = plain || all[i] == 0xFE0E;
  bool lacks = !has_all(face, all, count);
  if (!lacks && !asked) return face;
  bool emoji = !plain && (asked || vt_is_emoji(all[0]));
  int32_t colored = emoji ? vt_emoji_face(all[0]) : -1;
  if (colored >= 0) return colored;
  if (!lacks) return face;
  // The one that the letters before it came from, if it can: two fonts in one word look wrong.
  hb_script_t script = family_of(all[0]);
  if (!emoji && last->face >= 0 && last->from == face && last->script == script && has_all(last->face, all, count)) return last->face;
  int32_t other = vt_face_for(face, all, count, plain, s->language);
  if (other < 0) return face;
  if (!emoji) *last = (borrowed){face, other, script};
  return other;
}

static void part_all(vtext_text *t) {
  const vtext_source *s = t->source;
  const uint16_t *u = s->units;
  bool simple = true;
  for (int32_t i = 0; i < s->length && simple; i++) simple = u[i] < 0x300;
  uint8_t *marks = simple ? NULL : vtext_marked(u, s->length, VTEXT_GRAPHEME);
  int32_t run = 0;
  const vtext_paragraph *p = s->paragraphs;
  hb_script_t script = HB_SCRIPT_COMMON;
  borrowed last = {-1, -1, HB_SCRIPT_COMMON};
  for (int32_t i = 0, end; i < s->length; i = end) {
    if (i >= p->end || i == 0) {
      while (p->end <= i) p++;
      script = script_after(u, i, p->end);
    }
    while (run + 1 < s->run_count && s->run_starts[run + 1] <= i) run++;
    // A grapheme, in one run.
    int32_t past = run + 1 < s->run_count ? s->run_starts[run + 1] : s->length;
    end = i + 1;
    while (!simple && end < past && !(marks[end] & VTEXT_GRAPHEME)) end++;
    int32_t next;
    hb_script_t its = script_of(vt_character(u, s->length, i, &next));
    if (its != HB_SCRIPT_COMMON) script = its;
    part(t, i, run, face_for(s, s->runs[run].face, i, end, &last), script);
  }
  free(marks);
}

// The user's, as the first text without one of its own found it: to look through the environment for each text takes a
// twentieth of laying it out. (HarfBuzz keeps its languages for good, so whichever thread finds it first, it is the same.)
_Atomic(hb_language_t) vt_users_language;

// HarfBuzz asks the C library for the user's, which knows it only once the program has called `setlocale`.
static hb_language_t language_of(const char *said) {
  static const char *const names[] = {"LC_ALL", "LC_CTYPE", "LANG"};
  bool own = said[0];
  hb_language_t users = own ? NULL : vt_users_language;
  if (users) return users;
  for (int i = 0; i < 3 && !said[0]; i++) {
    const char *is = getenv(names[i]);
    if (is) said = is;
  }
  hb_language_t is = said[0] ? hb_language_from_string(said, (int)strcspn(said, ".@")) : hb_language_get_default();
  if (!own) vt_users_language = is;
  return is;
}

vtext_text *vtext_open(const vtext_source *source) {
  vtext_text *t = calloc(1, sizeof *t);
  t->source = source;
  if (!vt_face_at(0)) return t; // no libraries, or no font at all
  t->levels = malloc((size_t)source->length + 1);
  t->leveled = calloc((size_t)source->paragraph_count + 1, sizeof *t->leveled);
  t->buffer = hb_buffer_create();
  t->language = language_of(source->language);
  part_all(t);
  return t;
}

void vtext_close(vtext_text *t) {
  if (t->buffer) hb_buffer_destroy(t->buffer);
  free(t->parts);
  free(t->levels);
  free(t->leveled);
  free(t->line);
  free(t);
}

// --- Shaping.

static vtext_shaped *more(vtext_text *t, int32_t count) {
  if (t->made + count > t->line_room) {
    t->line_room = (t->made + count) * 2;
    t->line = realloc(t->line, (size_t)t->line_room * sizeof *t->line);
  }
  t->made += count;
  return t->line + t->made - count;
}

// Shapes [`start`, `end`) of `text`, whose units from `low` to `high` may tell how its ends look. Clusters are its indices.
// Gives how wide it is.
static double shape(vtext_text *t, const uint16_t *text, int32_t low, int32_t high, int32_t start, int32_t end,
                    const stretch *of, bool rtl, int32_t flags) {
  const vtext_run *run = &t->source->runs[of->run];
  const vt_face *f = vt_face_at(of->face);
  hb_buffer_t *b = t->buffer;
  hb_buffer_clear_contents(b);
  hb_buffer_add_utf16(b, text + low, high - low, (unsigned)(start - low), end - start);
  hb_buffer_set_direction(b, rtl ? HB_DIRECTION_RTL : HB_DIRECTION_LTR);
  hb_buffer_set_script(b, of->script);
  hb_buffer_set_language(b, t->language);
  hb_buffer_set_flags(b, HB_BUFFER_FLAG_REMOVE_DEFAULT_IGNORABLES);
  static const hb_feature_t apart[] = {{HB_TAG('l', 'i', 'g', 'a'), 0, 0, (unsigned)-1},
                                       {HB_TAG('c', 'l', 'i', 'g'), 0, 0, (unsigned)-1}};
  bool spaced = run->spacing != 0;
  hb_shape(f->shapes, b, apart, spaced ? 2 : 0);
  unsigned count = 0;
  const hb_glyph_info_t *info = hb_buffer_get_glyph_infos(b, &count);
  const hb_glyph_position_t *at = hb_buffer_get_glyph_positions(b, &count);
  double unit = f->unit * (double)run->size, wide = 0;
  vtext_shaped *out = more(t, (int32_t)count);
  for (unsigned i = 0; i < count; i++) {
    double advance = at[i].x_advance * unit;
    if (spaced && (i + 1 == count || info[i + 1].cluster != info[i].cluster)) {
      // On the right of the letter, and not where it joins its neighbour there.
      int32_t right = rtl ? (int32_t)info[i].cluster : i + 1 < count ? (int32_t)info[i + 1].cluster : end - low;
      if (!vt_joins(text + low, high - low, right)) advance += (double)run->spacing;
    }
    out[i] = (vtext_shaped){.face = of->face,
                            .size = run->size,
                            .glyph = (int32_t)info[i].codepoint,
                            .cluster = (int32_t)info[i].cluster + low,
                            .advance = (float)advance,
                            .dx = (float)(at[i].x_offset * unit),
                            .dy = at[i].y_offset ? (float)(-at[i].y_offset * unit) : 0,
                            .flags = flags | (rtl ? VTEXT_RTL : 0)};
    wide += (double)out[i].advance;
  }
  return wide;
}

static int32_t part_at(const vtext_text *t, int32_t at) {
  int32_t low = 0, high = t->count - 1;
  while (low < high) {
    int32_t middle = (low + high + 1) / 2;
    if (t->parts[middle].start <= at) low = middle;
    else high = middle - 1;
  }
  return low;
}

// A part of a line: one level, one stretch, and a tab or a character that shows nothing by itself.
typedef struct piece {
  int32_t start, end, part;
  uint8_t level;
  int32_t first, count; // its glyphs in `line`
} piece;

static bool is_silent(uint16_t c) { return c < 0x20 || (c >= 0x7F && c < 0xA0) || vtext_ends_line(c); }

static int32_t pieces_of(vtext_text *t, int32_t start, int32_t end, const uint8_t *levels, piece **into) {
  const uint16_t *u = t->source->units;
  int32_t count = 0, room = 0, k = part_at(t, start);
  for (int32_t i = start; i < end;) {
    while (k + 1 < t->count && t->parts[k + 1].start <= i) k++;
    int32_t past = k + 1 < t->count && t->parts[k + 1].start < end ? t->parts[k + 1].start : end, to = i + 1;
    bool alone = is_silent(u[i]);
    while (!alone && to < past && levels[to - start] == levels[i - start] && !is_silent(u[to])) to++;
    if (count == room) *into = realloc(*into, (size_t)(room = room ? room * 2 : 16) * sizeof **into);
    (*into)[count++] = (piece){.start = i, .end = to, .part = k, .level = levels[i - start]};
    i = to;
  }
  return count;
}

// Puts the pieces in the order they are seen (UAX 9, L2).
static void reorder(piece *all, int32_t count) {
  uint8_t most = 0;
  for (int32_t i = 0; i < count; i++) if (all[i].level > most) most = all[i].level;
  for (uint8_t level = most; level > 0; level--) {
    for (int32_t i = 0; i < count; i++) {
      if (all[i].level < level) continue;
      int32_t past = i;
      while (past < count && all[past].level >= level) past++;
      for (int32_t a = i, b = past - 1; a < b; a++, b--) {
        piece p = all[a];
        all[a] = all[b];
        all[b] = p;
      }
      i = past;
    }
  }
}

// Isolates and embeddings, which a line's end takes with the white space (UAX 9, L1).
// (U+200E and U+200F are letters in this: who writes one there wants the white space before it to stay.)
static bool hangs(uint16_t c) {
  return vtext_is_space(c) || vtext_ends_line(c) || (c >= 0x2066 && c <= 0x2069) || (c >= 0x202A && c <= 0x202E) ||
         c == 0x200B || c == 0xFEFF;
}

static void shape_mark(vtext_text *t, uint16_t mark, int32_t like, bool rtl) {
  const vtext_source *s = t->source;
  int32_t run = vtext_run_at(s, like);
  uint32_t c = mark;
  int32_t face = s->runs[run].face;
  if (!vt_has(vt_face_at(face), c)) {
    int32_t other = vt_face_for(face, &c, 1, false, s->language);
    if (other >= 0) face = other;
  }
  stretch of = {.run = run, .face = face, .script = HB_SCRIPT_LATIN};
  int32_t before = t->made;
  shape(t, &mark, 0, 1, 0, 1, &of, rtl, VTEXT_ADDED);
  for (int32_t i = before; i < t->made; i++) t->line[i].cluster = like;
}

void vtext_shape(vtext_text *t, int32_t start, int32_t end, uint16_t mark, int32_t like, vtext_glyphs *into) {
  if (!t->buffer) return;
  const vtext_source *s = t->source;
  const vtext_paragraph *p = vtext_paragraph_at(s, start < s->length ? start : s->length - 1);
  bool *known = &t->leveled[p - s->paragraphs];
  if (!*known) vt_levels(s->units + p->start, p->end - p->start, p->rtl, t->levels + p->start);
  *known = true;

  t->made = 0;
  uint8_t few[256], *levels = end - start > 256 ? malloc((size_t)(end - start)) : few;
  if (end > start) memcpy(levels, t->levels + start, (size_t)(end - start));
  for (int32_t i = end - 1; i >= start && hangs(s->units[i]); i--) levels[i - start] = p->rtl;
  piece *all = NULL;
  int32_t count = pieces_of(t, start, end, levels, &all);
  if (levels != few) free(levels);
  reorder(all, count);

  // From where the line starts, as tabs count from there: from the right in a paragraph that reads so.
  double pen = 0;
  for (int32_t n = 0; n < count; n++) {
    piece *w = &all[p->rtl ? count - 1 - n : n];
    const stretch *of = &t->parts[w->part];
    const vtext_run *run = &s->runs[of->run];
    w->first = t->made;
    if (s->units[w->start] == '\t') {
      double wide = (floor(pen / s->tab) + 1) * s->tab - pen;
      const vt_face *f = vt_face_at(run->face);
      *more(t, 1) = (vtext_shaped){.face = run->face, .size = run->size, .glyph = f->blank, .cluster = w->start,
                                   .advance = (float)wide, .flags = w->level & 1 ? VTEXT_RTL : 0};
      pen += (double)(float)wide;
    } else if (!is_silent(s->units[w->start])) {
      pen += shape(t, s->units, p->start, p->end, w->start, w->end, of, w->level & 1, 0);
    }
    w->count = t->made - w->first;
  }
  piece added = {.first = t->made};
  if (mark) shape_mark(t, mark, like, p->rtl);
  added.count = t->made - added.first;

  // In a paragraph that reads from the right the mark is on the left.
  vtext_shaped *out = vtext_more(into, t->made);
  for (int32_t n = 0; n <= count; n++) {
    const piece *w = p->rtl ? (n ? &all[n - 1] : &added) : (n < count ? &all[n] : &added);
    if (w->count) memcpy(out, t->line + w->first, (size_t)w->count * sizeof *out);
    out += w->count;
  }
  free(all);
}
