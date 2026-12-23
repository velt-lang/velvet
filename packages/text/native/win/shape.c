// system.h on DirectWrite: the glyphs of a line.
//
// A paragraph is cut once into pieces: a piece has one run, script, direction and font. Each is shaped when a line first
// needs it, and kept; a line takes the glyphs of its part of each and puts the pieces in the order they are seen.
#include "win.h"

#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

// The longest piece, in units: what is shaped anew when a line's end parts a ligature.
enum { MOST = 512 };
enum { ZWNJ = 0x200C, ZWJ = 0x200D };

typedef enum { LETTERS, TAB, NOTHING } kind;

typedef struct {
  int32_t start, end;  // in its paragraph
  kind kind;
  uint8_t level;
  int32_t run, face;
  float size;
  DWRITE_SCRIPT_ANALYSIS script;
  // Once shaped: its glyphs in the order they are read, and for each unit, and the end, the first glyph of its cluster.
  vtext_shaped *glyphs;
  int32_t *first;
} piece;

typedef struct {
  int32_t from, to;
  DWRITE_SCRIPT_ANALYSIS script;
} stretch;

// A paragraph, or a mark that stands alone.
typedef struct {
  const uint16_t *units;
  int32_t length;
  int32_t start;  // in the text
  int32_t run;    // of all of it; -1: as the text has them
  bool rtl;
  uint8_t *levels;
  piece *pieces;
  int32_t count, room;
} paragraph;

// Letters for which the system's answer is kept: whole texts are made of them, and each question takes longer than shaping.
typedef enum { OTHERS, IDEOGRAPHS, KANA, HANGUL, PICTURES, BLOCKS } block;
typedef struct {
  int32_t own, other;  // for what `own` lacks; `own` -1: not asked yet
  float scale;
} fallback;

struct vtext_text {
  const vtext_source *source;
  fallback known[BLOCKS];
  WCHAR language[LOCALE_NAME_MAX_LENGTH];
  paragraph *paragraphs;  // as the source's; those without units are not looked at yet
};

static IDWriteTextAnalyzer *analyzer(void) {
  static IDWriteTextAnalyzer *one;
  if (!one && FAILED(IDWriteFactory_CreateTextAnalyzer((IDWriteFactory *)vtext_factory(), &one))) abort();
  return one;
}

// ---- What DirectWrite asks of a text, and tells about it. Both live on the stack for one call, so nobody counts.

typedef struct {
  IDWriteTextAnalysisSource asked;
  IDWriteTextAnalysisSink told;
  const paragraph *p;
  const WCHAR *language;
  stretch *scripts;
  int32_t count, room;
} talk;
static talk *of_source(IDWriteTextAnalysisSource *s) { return (talk *)((char *)s - offsetof(talk, asked)); }
static talk *of_sink(IDWriteTextAnalysisSink *s) { return (talk *)((char *)s - offsetof(talk, told)); }

static HRESULT WINAPI source_query(IDWriteTextAnalysisSource *s, REFIID id, void **out) {
  bool known = IsEqualGUID(id, &IID_IUnknown) || IsEqualGUID(id, &IID_IDWriteTextAnalysisSource);
  *out = known ? s : NULL;
  return known ? S_OK : E_NOINTERFACE;
}
static ULONG WINAPI source_count(IDWriteTextAnalysisSource *s) { return (void)s, 1; }
static HRESULT WINAPI text_from(IDWriteTextAnalysisSource *s, UINT32 at, const WCHAR **text, UINT32 *length) {
  const paragraph *p = of_source(s)->p;
  bool in = at < (UINT32)p->length;
  *text = in ? (const WCHAR *)p->units + at : NULL;
  *length = in ? (UINT32)p->length - at : 0;
  return S_OK;
}
static HRESULT WINAPI text_before(IDWriteTextAnalysisSource *s, UINT32 at, const WCHAR **text, UINT32 *length) {
  const paragraph *p = of_source(s)->p;
  bool in = at > 0 && at <= (UINT32)p->length;
  *text = in ? (const WCHAR *)p->units : NULL;
  *length = in ? at : 0;
  return S_OK;
}
static DWRITE_READING_DIRECTION WINAPI direction(IDWriteTextAnalysisSource *s) {
  return of_source(s)->p->rtl ? DWRITE_READING_DIRECTION_RIGHT_TO_LEFT : DWRITE_READING_DIRECTION_LEFT_TO_RIGHT;
}
static HRESULT WINAPI language_at(IDWriteTextAnalysisSource *s, UINT32 at, UINT32 *length, const WCHAR **name) {
  *length = (UINT32)of_source(s)->p->length - at;
  *name = of_source(s)->language;
  return S_OK;
}
static HRESULT WINAPI digits_at(IDWriteTextAnalysisSource *s, UINT32 at, UINT32 *length,
                                IDWriteNumberSubstitution **digits) {
  *length = (UINT32)of_source(s)->p->length - at;
  *digits = NULL;
  return S_OK;
}
static IDWriteTextAnalysisSourceVtbl source_calls = {source_query, source_count, source_count, text_from,
                                                     text_before,  direction,    language_at,  digits_at};

static HRESULT WINAPI sink_query(IDWriteTextAnalysisSink *s, REFIID id, void **out) {
  bool known = IsEqualGUID(id, &IID_IUnknown) || IsEqualGUID(id, &IID_IDWriteTextAnalysisSink);
  *out = known ? s : NULL;
  return known ? S_OK : E_NOINTERFACE;
}
static ULONG WINAPI sink_count(IDWriteTextAnalysisSink *s) { return (void)s, 1; }
static HRESULT WINAPI script_is(IDWriteTextAnalysisSink *s, UINT32 at, UINT32 length, const DWRITE_SCRIPT_ANALYSIS *a) {
  talk *t = of_sink(s);
  if (t->count == t->room) {
    t->room = t->room ? t->room * 2 : 8;
    t->scripts = realloc(t->scripts, (size_t)t->room * sizeof *t->scripts);
  }
  t->scripts[t->count++] = (stretch){.from = (int32_t)at, .to = (int32_t)(at + length), .script = *a};
  return S_OK;
}
static HRESULT WINAPI breaks_are(IDWriteTextAnalysisSink *s, UINT32 at, UINT32 n, const DWRITE_LINE_BREAKPOINT *b) {
  return (void)s, (void)at, (void)n, (void)b, S_OK;
}
static HRESULT WINAPI level_is(IDWriteTextAnalysisSink *s, UINT32 at, UINT32 n, UINT8 given, UINT8 found) {
  return (void)s, (void)at, (void)n, (void)given, (void)found, S_OK;
}
static HRESULT WINAPI digits_are(IDWriteTextAnalysisSink *s, UINT32 at, UINT32 n, IDWriteNumberSubstitution *d) {
  return (void)s, (void)at, (void)n, (void)d, S_OK;
}
static IDWriteTextAnalysisSinkVtbl sink_calls = {sink_query, sink_count, sink_count, script_is,
                                                 breaks_are, level_is,   digits_are};

// ---- Pieces

static int32_t run_of(const vtext_text *t, const paragraph *p, int32_t at) {
  return p->run >= 0 ? p->run : vtext_run_at(t->source, p->start + at);
}

static void add_piece(paragraph *p, piece one) {
  if (p->count == p->room) {
    p->room = p->room ? p->room * 2 : 4;
    p->pieces = realloc(p->pieces, (size_t)p->room * sizeof *p->pieces);
  }
  one.level = p->levels[one.start];
  p->pieces[p->count++] = one;
}

// Shows nothing by itself, so a font may lack it.
static bool shows_nothing(uint32_t c) {
  return c == ZWNJ || c == ZWJ || (c >= 0xFE00 && c <= 0xFE0F) || (c >= 0xE0000 && c <= 0xE0FFF);
}

// `face` has all of the grapheme [`from`, `to`). An accent that it lacks may be part of a letter that it has: DirectWrite puts
// the two together itself, but only in a font it is given.
static bool covers(const paragraph *p, int32_t from, int32_t to, int32_t face) {
  enum { LONGEST = 32 };
  uint16_t units[LONGEST], glyphs[LONGEST];
  uint32_t characters[LONGEST];
  for (int composed = 0; composed < 2; composed++) {
    const uint16_t *u = p->units + from;
    int32_t length = to - from, n = 0;
    if (length > LONGEST) return false;
    if (composed) {
      length = NormalizeString(NormalizationC, (const WCHAR *)u, length, (WCHAR *)units, LONGEST);
      u = units;
    }
    for (int32_t i = 0; i < length; i++) {
      uint32_t c = vtext_character(u, length, i);
      i += c > 0xFFFF;
      if (!shows_nothing(c)) characters[n++] = c;
    }
    vtext_glyphs_of(face, characters, n, glyphs);
    bool all = length > 0;
    for (int32_t i = 0; i < n; i++) all = all && glyphs[i];
    if (all) return true;
  }
  return false;
}

// The face for the grapheme [`from`, `to`), which `own` lacks something of or which says how it wants to be seen: U+FE0F
// after an emoji asks for the picture, U+FE0E for the plain shape. `ASK`: the system is to be asked.
enum { ASK = -1 };
static int32_t face_for(const paragraph *p, int32_t from, int32_t to, int32_t own) {
  uint16_t wants = 0;
  for (int32_t i = from, before = from; i < to; i++) {
    if ((p->units[i] & 0xFFFE) == 0xFE0E && i > from && vtext_is_emoji(vtext_character(p->units, to, before))) wants = p->units[i];
    if (p->units[i] < 0xDC00 || p->units[i] > 0xDFFF) before = i;
  }
  if (wants == 0xFE0F) {
    int32_t emoji = vtext_find("emoji", 400, 0);
    if (covers(p, from, to, emoji)) return emoji;
  }
  bool picture = wants == 0xFE0E && IDWriteFontFace5_IsColorFont(vtext_font_at(own));
  if (picture || (wants && !covers(p, from, to, own))) {
    // The system would answer with the picture, whatever that lacks.
    int32_t plain = vtext_find("Segoe UI Symbol", 400, 0);
    if (plain >= 0 && covers(p, from, to, plain)) return plain;
  }
  return covers(p, from, to, own) ? own : ASK;
}

static block block_of(uint32_t c) {
  if ((c >= 0x3400 && c <= 0x9FFF) || (c >= 0x20000 && c <= 0x3FFFF)) return IDEOGRAPHS;
  if (c >= 0x3041 && c <= 0x30FF) return KANA;
  if (c >= 0xAC00 && c <= 0xD7A3) return HANGUL;
  return c >= 0x1F300 && c <= 0x1FAFF ? PICTURES : OTHERS;
}

// How far from `from` the font `face` has all, up to `to`, of letters that belong to `b`.
static int32_t reach(const paragraph *p, const uint8_t *marks, int32_t from, int32_t to, block b, int32_t face) {
  uint32_t characters[MOST];
  uint16_t glyphs[MOST];
  int32_t n = 0, end = from;
  for (int32_t i = from; i < to; i++) {
    uint32_t c = vtext_character(p->units, to, i);
    if (!shows_nothing(c) && block_of(c) != b) break;
    i += c > 0xFFFF;
    characters[n++] = c;
  }
  vtext_glyphs_of(face, characters, n, glyphs);
  for (int32_t i = from, k = 0; k < n && (glyphs[k] || shows_nothing(characters[k])); k++) {
    i += characters[k] > 0xFFFF ? 2 : 1;
    if (i == to || marks[i] & VTEXT_GRAPHEME) end = i;
  }
  return end;
}

// Finds a font for the start of [`at`, `to`), which `own` lacks, and gives where its part ends.
static int32_t fall_back(vtext_text *t, talk *k, const uint8_t *marks, int32_t at, int32_t to, int32_t own, fallback *f) {
  block b = block_of(vtext_character(k->p->units, to, at));
  fallback *known = &t->known[b];
  if (b != OTHERS && known->own == own) {
    int32_t end = reach(k->p, marks, at, to, b, known->other);
    *f = *known;
    if (end > at) return end;
  }
  int32_t length = to - at;
  *f = (fallback){.own = own, .scale = 1};
  f->other = vtext_fallback(&k->asked, at, &length, own, &f->scale);
  if (f->other >= 0) *known = *f;
  // Whole graphemes only.
  int32_t end = at + max(length, 1);
  while (end < to && !(marks[end] & VTEXT_GRAPHEME)) end++;
  return end;
}

// Adds [`from`, `to`), at most MOST long and alike but for the fonts, as pieces of one font each.
static void add_fonts(vtext_text *t, paragraph *p, talk *k, const uint8_t *marks, int32_t from, int32_t to, piece like, const vtext_run *run) {
  uint32_t characters[MOST];
  uint16_t glyphs[MOST];
  int32_t faces[MOST];  // by the unit a grapheme starts at
  int32_t n = 0, own = like.face, first = p->count;
  for (int32_t i = from; i < to; i++) {
    characters[n] = vtext_character(p->units, to, i);
    i += characters[n++] > 0xFFFF;
  }
  vtext_glyphs_of(own, characters, n, glyphs);
  bool any = false;
  for (int32_t at = from, end, next = 0; at < to; at = end) {
    bool plain = true;  // all is there, and nothing special is asked for
    end = at;
    do {
      uint32_t c = characters[next];
      plain = plain && (c & 0xFFFFFFFE) != 0xFE0E && (glyphs[next] || shows_nothing(c));
      end += c > 0xFFFF ? 2 : 1;
      next++;
    } while (end < to && !(marks[end] & VTEXT_GRAPHEME));
    faces[at - from] = own;
    if (!plain) faces[at - from] = face_for(p, at, end, own);
    any = any || faces[at - from] != own;
  }
  if (!any) {
    like.start = from, like.end = to;
    add_piece(p, like);
    return;
  }
  for (int32_t at = from, end; at < to; at = end) {
    int32_t face = faces[at - from];
    for (end = at + 1; end < to && (!(marks[end] & VTEXT_GRAPHEME) || faces[end - from] == face);) end++;
    like.face = face;
    like.size = run->size;
    if (face == ASK) {
      fallback found;
      end = fall_back(t, k, marks, at, end, own, &found);
      like.face = found.other >= 0 ? found.other : own;
      if (found.other >= 0) like.size *= found.scale;
    }
    piece *before = p->count > first ? &p->pieces[p->count - 1] : NULL;
    if (before && before->face == like.face && before->size == like.size) {
      before->end = end;
      continue;
    }
    like.start = at, like.end = end;
    add_piece(p, like);
  }
}

// Where a stretch of letters that is too long for a piece is parted: after a space, else between two graphemes.
static int32_t part_at(const paragraph *p, const uint8_t *marks, int32_t from) {
  int32_t least = from + MOST / 2, most = from + MOST;
  for (int32_t i = most; i > least; i--) {
    if (p->units[i - 1] == ' ' && marks[i] & VTEXT_GRAPHEME) return i;
  }
  for (int32_t i = most; i > from; i--) {
    if (marks[i] & VTEXT_GRAPHEME) return i;
  }
  // A letter with hundreds of accents; but never the halves of a character.
  return most - (p->units[most] >= 0xDC00 && p->units[most] <= 0xDFFF);
}

static bool is_japanese(uint16_t c) { return c >= 0x3000 && c <= 0x9FFF; }
static bool in_letters(uint16_t c) { return c != '\t' && !vtext_is_control(c); }

static void cut(vtext_text *t, paragraph *p) {
  const vtext_source *s = t->source;
  size_t n = (size_t)p->length;
  p->levels = malloc(n);
  vtext_levels(p->units, p->length, p->rtl, p->levels);
  uint8_t *marks = calloc(n + 1, 1);
  vtext_marks(p->units, p->length, "", VTEXT_GRAPHEME, marks);
  talk k = {.asked = {&source_calls}, .told = {&sink_calls}, .p = p, .language = t->language};
  IDWriteTextAnalyzer_AnalyzeScript(analyzer(), &k.asked, 0, (UINT32)n, &k.told);
  for (int32_t at = 0, end, script = 0; at < p->length; at = end) {
    int32_t run = run_of(t, p, at);
    const vtext_run *r = &s->runs[run];
    while (script + 1 < k.count && k.scripts[script].to <= at) script++;
    piece like = {.kind = LETTERS, .run = run, .face = r->face, .size = r->size};
    if (k.count) like.script = k.scripts[script].script;
    end = at + 1;
    if (!in_letters(p->units[at])) {
      like.kind = p->units[at] == '\t' ? TAB : NOTHING;
      like.start = at, like.end = end;
      add_piece(p, like);
      continue;
    }
    int32_t most = p->length;
    if (k.count && k.scripts[script].to > at) {
      int32_t last = script;
      // Japanese changes its script every few letters, and its fonts treat them alike.
      while (last + 1 < k.count && k.scripts[last].to - at < MOST && is_japanese(p->units[k.scripts[last].to - 1]) &&
             is_japanese(p->units[k.scripts[last].to]))
        last++;
      most = min(most, k.scripts[last].to);
    }
    if (p->run < 0 && run + 1 < s->run_count) most = min(most, s->run_starts[run + 1] - p->start);
    while (end < most && end - at <= MOST && p->levels[end] == p->levels[at] && in_letters(p->units[end])) end++;
    if (end - at > MOST) end = part_at(p, marks, at);
    add_fonts(t, p, &k, marks, at, end, like, r);
  }
  free(k.scripts);
  free(marks);
}

// ---- Shaping

// Shapes `q`, one of letters. Letters that join what is before or after it are told so by a joiner there, whose glyphs are
// left out again.
static void shape(const vtext_text *t, const paragraph *p, piece *q) {
  const vtext_run *run = &t->source->runs[q->run];
  int32_t length = q->end - q->start;
  bool before = vtext_joins(p->units, p->length, q->start), after = vtext_joins(p->units, p->length, q->end);
  UINT32 n = (UINT32)(length + before + after), room = n * 3 / 2 + 16, count = 0;
  WCHAR *text = malloc(n * sizeof *text);
  if (before) text[0] = ZWJ;
  memcpy(text + before, p->units + q->start, (size_t)length * sizeof *text);
  if (after) text[n - 1] = ZWJ;

  // Letters that are set apart form no ligatures for looks.
  DWRITE_FONT_FEATURE apart[] = {{DWRITE_FONT_FEATURE_TAG_STANDARD_LIGATURES, 0},
                                 {DWRITE_FONT_FEATURE_TAG_CONTEXTUAL_LIGATURES, 0}};
  DWRITE_TYPOGRAPHIC_FEATURES set = {apart, 2};
  const DWRITE_TYPOGRAPHIC_FEATURES *sets = &set;
  UINT32 ranges = run->spacing != 0;
  IDWriteFontFace *font = (IDWriteFontFace *)vtext_font_at(q->face);
  bool rtl = q->level & 1;
  // The parts of a picture lie as they do from left to right, whichever way the text goes: the font knows no other.
  bool picture = rtl && IDWriteFontFace5_IsColorFont(vtext_font_at(q->face));
  BOOL turned = rtl && !picture;

  UINT16 *map = malloc(n * sizeof *map), *glyphs = NULL;
  DWRITE_SHAPING_TEXT_PROPERTIES *of_text = malloc(n * sizeof *of_text);
  DWRITE_SHAPING_GLYPH_PROPERTIES *of_glyphs = NULL;
  HRESULT done;
  for (;; room *= 2) {
    glyphs = realloc(glyphs, room * sizeof *glyphs);
    of_glyphs = realloc(of_glyphs, room * sizeof *of_glyphs);
    done = IDWriteTextAnalyzer_GetGlyphs(analyzer(), text, n, font, FALSE, turned, &q->script, t->language, NULL,
                                         ranges ? &sets : NULL, ranges ? &n : NULL, ranges, room, map, of_text, glyphs,
                                         of_glyphs, &count);
    if (done != E_NOT_SUFFICIENT_BUFFER || room > 65535) break;
  }
  FLOAT *advances = calloc(room, sizeof *advances);
  DWRITE_GLYPH_OFFSET *offsets = calloc(room, sizeof *offsets);
  if (SUCCEEDED(done))
    done = IDWriteTextAnalyzer_GetGlyphPlacements(analyzer(), text, map, of_text, n, glyphs, of_glyphs, count, font,
                                                  q->size, FALSE, turned, &q->script, t->language, ranges ? &sets : NULL,
                                                  ranges ? &n : NULL, ranges, advances, offsets);
  if (FAILED(done)) count = 0;

  q->glyphs = malloc((count + 1) * sizeof *q->glyphs);
  q->first = calloc((size_t)length + 1, sizeof *q->first);
  uint32_t joiner = ZWJ;
  uint16_t joining = 0;
  vtext_glyphs_of(q->face, &joiner, 1, &joining);
  int32_t kept = 0;
  for (UINT32 i = 0, end; i < n && count; i = end) {
    for (end = i + 1; end < n && map[end] == map[i];) end++;
    UINT32 last = end < n ? map[end] : count;
    // What of this cluster is the piece's own; nothing, when it is a joiner's.
    int32_t from = max((int32_t)i - before, 0), to = min((int32_t)end - before, length);
    if (from >= to) continue;
    bool holds = (before && i == 0) || (after && end == n);
    int32_t begin = kept;
    for (UINT32 k = map[i]; k < last; k++) {
      UINT32 g = picture ? map[i] + last - 1 - k : k;
      if (holds && glyphs[g] == joining && advances[g] == 0 && last - map[i] > 1) continue;
      q->glyphs[kept++] = (vtext_shaped){.face = q->face,
                                         .size = q->size,
                                         .glyph = glyphs[g],
                                         .cluster = p->start + q->start + from,
                                         .advance = advances[g],
                                         .dx = turned ? 0 - offsets[g].advanceOffset : offsets[g].advanceOffset,
                                         .dy = 0 - offsets[g].ascenderOffset};
    }
    for (int32_t k = from; k < to; k++) q->first[k] = begin;
    // On the right of the letter, and not where it joins its neighbour there.
    bool joins = run->spacing != 0 && vtext_joins(p->units, p->length, q->start + (rtl ? from : to));
    if (kept > begin && !joins) q->glyphs[rtl ? begin : kept - 1].advance += run->spacing;
  }
  q->first[length] = kept;
  free(text);
  free(map);
  free(glyphs);
  free(of_text);
  free(of_glyphs);
  free(advances);
  free(offsets);
}

static void drop_piece(piece *q) {
  free(q->glyphs);
  free(q->first);
}
static void drop_paragraph(paragraph *p) {
  for (int32_t i = 0; i < p->count; i++) drop_piece(&p->pieces[i]);
  free(p->pieces);
  free(p->levels);
}

vtext_text *vtext_open(const vtext_source *source) {
  vtext_text *t = calloc(1, sizeof *t);
  t->source = source;
  for (int i = 0; i < BLOCKS; i++) t->known[i].own = -1;
  t->paragraphs = calloc((size_t)source->paragraph_count + 1, sizeof *t->paragraphs);
  if (!source->language[0] ||
      !MultiByteToWideChar(CP_UTF8, 0, source->language, -1, t->language, LOCALE_NAME_MAX_LENGTH))
    GetUserDefaultLocaleName(t->language, LOCALE_NAME_MAX_LENGTH);
  return t;
}
void vtext_close(vtext_text *t) {
  for (int32_t i = 0; i < t->source->paragraph_count; i++) drop_paragraph(&t->paragraphs[i]);
  free(t->paragraphs);
  free(t);
}

// ---- A line

// Glyphs of one direction, in the order they are read.
typedef struct {
  const vtext_shaped *glyphs;
  int32_t count;
  uint8_t level;
  bool added;
  piece own;           // shaped for this line only, else empty
  vtext_shaped alone;  // a tab
} part;
typedef struct {
  part *all;
  int32_t count, room;
  double wide;
} parts;

static part *add_part(parts *l, uint8_t level) {
  if (l->count == l->room) {
    l->room = l->room ? l->room * 2 : 8;
    l->all = realloc(l->all, (size_t)l->room * sizeof *l->all);
  }
  part *one = &l->all[l->count++];
  *one = (part){.level = level};
  return one;
}

// Adds what of the piece `q` lies in [`from`, `to`), with the direction `level`.
static void take(const vtext_text *t, const paragraph *p, piece *q, int32_t from, int32_t to, uint8_t level, parts *l) {
  from = max(from, q->start);
  to = min(to, q->end);
  if (from >= to || q->kind == NOTHING) return;
  part *one = add_part(l, level);
  if (q->kind == TAB) {
    double tab = t->source->tab;
    uint32_t space = ' ';
    uint16_t glyph = 0;
    vtext_glyphs_of(q->face, &space, 1, &glyph);
    one->alone = (vtext_shaped){.face = q->face, .size = q->size, .glyph = glyph, .cluster = p->start + q->start,
                                .advance = (float)((floor(l->wide / tab) + 1) * tab - l->wide)};
    one->count = 1;
    l->wide += (double)one->alone.advance;
    return;
  }
  if (!q->glyphs) shape(t, p, q);
  int32_t a = from - q->start, b = to - q->start;
  bool whole = (a == 0 || q->first[a] != q->first[a - 1]) && (to == q->end || q->first[b] != q->first[b - 1]);
  if (!whole) {
    // The line's end parts a ligature.
    one->own = *q;
    one->own.start = from;
    one->own.end = to;
    shape(t, p, &one->own);
    q = &one->own;
    a = 0;
    b = to - from;
  }
  one->glyphs = q->glyphs + q->first[a];
  one->count = q->first[b] - q->first[a];
  for (int32_t i = 0; i < one->count; i++) l->wide += (double)one->glyphs[i].advance;
}

// The order in which parts are seen (UAX 9, L2).
static void reorder(parts *l) {
  int32_t highest = 0;
  for (int32_t i = 0; i < l->count; i++) highest = max(highest, l->all[i].level);
  for (int32_t level = highest; level > 0; level--) {
    for (int32_t i = 0; i < l->count; i++) {
      int32_t end = i;
      while (end < l->count && l->all[end].level >= level) end++;
      for (int32_t a = i, b = end - 1; a < b; a++, b--) {
        part swap = l->all[a];
        l->all[a] = l->all[b];
        l->all[b] = swap;
      }
      i = max(i, end - 1);
    }
  }
}

void vtext_shape(vtext_text *t, int32_t start, int32_t end, uint16_t mark, int32_t like, vtext_glyphs *into) {
  const vtext_source *s = t->source;
  const vtext_paragraph *given = vtext_paragraph_at(s, start);
  paragraph *p = &t->paragraphs[given - s->paragraphs];
  if (!p->units && end > start) {
    *p = (paragraph){.units = s->units + given->start, .length = given->end - given->start, .start = given->start,
                     .run = -1, .rtl = given->rtl};
    cut(t, p);
  }
  parts l = {0};
  int32_t from = start - given->start, to = end - given->start, seen = to;
  while (seen > from && vtext_trails(p->units[seen - 1])) seen--;
  int32_t low = 0, high = p->count - 1;
  while (low < high) {
    int32_t middle = (low + high + 1) / 2;
    if (p->pieces[middle].start <= from) low = middle;
    else high = middle - 1;
  }
  for (int32_t i = low; from < to && i < p->count && p->pieces[i].start < to; i++) {
    piece *q = &p->pieces[i];
    if (q->level == given->rtl) {
      take(t, p, q, from, to, q->level, &l);
      continue;
    }
    take(t, p, q, from, seen, q->level, &l);
    take(t, p, q, max(from, seen), to, given->rtl, &l);
  }
  paragraph alone = {.units = &mark, .length = 1, .run = vtext_run_at(s, like), .rtl = given->rtl};
  if (mark) {
    cut(t, &alone);
    for (int32_t i = 0; i < alone.count; i++) {
      take(t, &alone, &alone.pieces[i], 0, 1, given->rtl, &l);
      l.all[l.count - 1].added = true;
    }
  }
  reorder(&l);
  for (int32_t i = 0; i < l.count; i++) {
    const part *one = &l.all[i];
    bool rtl = one->level & 1;
    const vtext_shaped *glyphs = one->glyphs ? one->glyphs : &one->alone;
    vtext_shaped *out = vtext_more(into, one->count);
    for (int32_t k = 0; k < one->count; k++) {
      out[k] = glyphs[rtl ? one->count - 1 - k : k];
      out[k].flags = (rtl ? VTEXT_RTL : 0) | (one->added ? VTEXT_ADDED : 0);
      if (one->added) out[k].cluster = like;
    }
    drop_piece(&l.all[i].own);
  }
  if (mark) drop_paragraph(&alone);
  free(l.all);
}
