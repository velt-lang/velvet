// text (internal): what native/linux promises and no test in Velt can see. linux.test.velt builds and runs it, once as it
// is, once with "without", where the system has no ICU, and once with "deaf", where the desktop doesn't answer, and with
// "dots", where the font for a kind is made of pictures. Prints what doesn't hold, and gives 1.
#define _GNU_SOURCE
#include <dlfcn.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

#include "../../native/text.h"

static bool without;
static void *open_library(const char *file, int how) { return without && strstr(file, "libicu") ? NULL : dlopen(file, how); }
#define dlopen open_library
static char hyphen_folder[] = "/tmp/velvet-hyphens-XXXXXX";
#define VT_HYPHENS hyphen_folder
#include "../../native/linux/desktop.h"
#include "../../native/linux/fonts.h"
#include "../../native/linux/raster.h"
#include "../../native/linux/marks.c"
#undef dlopen

static int wrong;
static bool show;
static int32_t length_of(const char *text) {
  int32_t n = 0;
  for (; *text; text++) n += (uint8_t)*text >= 0xF0 ? 2 : ((uint8_t)*text & 0xC0) != 0x80;
  return n;
}
// The clusters of a text in one line as they are seen, and its marks: with and without ICU the same, in simple texts (`marks` NULL: they differ).
static double width; // of its lines; 0: one line
static void check(const char *text, const char *order, const char *marks) {
  int32_t n = length_of(text);
  vtext_run run = {.length = n, .face = vtext_face("", 400, 0), .size = 16};
  vtext_layout *l = vtext_layout_new(text, (int64_t)strlen(text), &run, 1, "", (vtext_options){.tab = 50, .wrap = 1, .width = width});
  vtext_info i = vtext_layout_info(l);
  vtext_glyph *g = malloc(sizeof *g * (size_t)(i.glyphs + 1));
  vtext_place *p = malloc(sizeof *p * (size_t)(i.glyphs + 1));
  vtext_line *lines = malloc(sizeof *lines * (size_t)(i.lines + 1));
  vtext_layout_copy(l, g, p, lines);
  char seen[256] = "", found[64] = "";
  for (int32_t k = 0; k < i.glyphs; k++) sprintf(seen + strlen(seen), "%d ", g[k].cluster);
  uint8_t into[64] = {0};
  vtext_breaks(text, (int64_t)strlen(text), into);
  for (int32_t k = 0; k <= n; k++) found[k] = (char)('0' + into[k]);
  if (strcmp(seen, order) || (marks && strcmp(found, marks))) {
    wrong = 1;
    printf("%s: %s %s, not %s %s\n", text, seen, found, order, marks ? marks : "");
  }
  vtext_layout_free(l);
  free(g);
  free(p);
  free(lines);
}

static void check_graphemes(const char *text, const char *should) {
  uint8_t into[16] = {0};
  char found[16] = "";
  vtext_breaks(text, (int64_t)strlen(text), into);
  for (int32_t k = 0; k <= length_of(text); k++) found[k] = (char)('0' + (into[k] & VTEXT_GRAPHEME));
  if (strcmp(found, should)) wrong = 1, printf("graphemes: %s, not %s\n", found, should);
}

// The glyphs of an Arabic text by cluster, with that many points between letters and in lines of that width.
typedef struct { int32_t glyph[32]; float dy[32]; double width; } joined;
static joined shape_joined(const char *text, float spacing, double narrow) {
  joined j = {0};
  vtext_run run = {.length = length_of(text), .face = vtext_face("", 400, 0), .size = 16, .spacing = spacing};
  vtext_layout *l = vtext_layout_new(text, (int64_t)strlen(text), &run, 1, "", (vtext_options){.tab = 50, .wrap = 1, .width = narrow});
  vtext_glyph g[64];
  vtext_place p[64];
  vtext_line lines[32];
  vtext_info i = vtext_layout_info(l);
  if (i.glyphs <= 64 && i.lines <= 32) vtext_layout_copy(l, g, p, lines);
  for (int32_t k = 0; k < i.glyphs && i.glyphs <= 64; k++) {
    j.glyph[g[k].cluster] = g[k].glyph;
    if (g[k].dy != 0) j.dy[g[k].cluster] = g[k].dy;
    j.width += (double)p[k].advance;
  }
  vtext_layout_free(l);
  return j;
}
static void check_joined(void) {
  // In lines of a letter each, they keep the shapes they have in the word; and nothing comes between them.
  joined whole = shape_joined("مرحبا", 0, 0), apart = shape_joined("مرحبا", 0, 1), wide = shape_joined("مرحبا", 5, 0);
  if (memcmp(whole.glyph, apart.glyph, sizeof whole.glyph)) wrong = 1, puts("letters at a line's end don't join");
  // Of its five letters the first has nothing on its right, and the third stands apart from the second. (Without ICU nobody
  // knows that of the third.)
  if (fabs(wide.width - whole.width - (without ? 5 : 10)) > 0.01 || memcmp(whole.glyph, wide.glyph, sizeof whole.glyph))
    wrong = 1, printf("spacing in letters that join: %g more\n", wide.width - whole.width);
  double more = shape_joined("ab ab", 5, 0).width - shape_joined("ab ab", 0, 0).width;
  if (fabs(more - 25) > 0.01) wrong = 1, printf("spacing in five letters: %g more\n", more);
  // A mark over a mark over a letter.
  if (shape_joined("بَّ", 0, 0).dy[0] == 0) wrong = 1, puts("marks lie at the base line");
}

// A picture is clear all round, and in colour no more than its alpha.
static void check_picture(const char *text, double size, bool color) {
  int32_t n = length_of(text);
  vtext_run run = {.length = n, .face = vtext_face("", 400, 0), .size = (float)size};
  vtext_layout *l = vtext_layout_new(text, (int64_t)strlen(text), &run, 1, "", (vtext_options){.tab = 50});
  vtext_glyph g[8];
  vtext_place p[8];
  vtext_line line[2];
  if (vtext_layout_info(l).glyphs > 8) return;
  vtext_layout_copy(l, g, p, line);
  for (int32_t quarter = 0; quarter < 4; quarter++) {
    vtext_image i = vtext_picture(g[0].face, size, g[0].glyph, 1.5, quarter);
    size_t bytes = i.color ? 4 : 1, row = (size_t)i.width * bytes, all = row * (size_t)i.height;
    uint8_t *pixels = calloc(all + 1, 1);
    long edge = 0, inside = 0, over = 0;
    int32_t drawn = vtext_pixels(g[0].face, size, g[0].glyph, 1.5, quarter, i, pixels);
    for (size_t k = 0; k < all; k++) {
      size_t x = k % row / bytes, y = k / row;
      if (!x || !y || x + 1 == (size_t)i.width || y + 1 == (size_t)i.height) edge += pixels[k];
      inside += pixels[k];
      if (i.color) over += pixels[k] > pixels[k / 4 * 4 + 3];
    }
    if (!drawn || edge || !inside || over || i.color != color) {
      wrong = 1;
      printf("%s at %g: drawn %d, at its edge %ld, in it %ld, over its alpha %ld, color %d\n", text, size, drawn, edge, inside,
             over, i.color);
    }
    free(pixels);
  }
  vtext_layout_free(l);
}

// --- Fonts of the program's own.

// (system.h has it soon.)
int32_t vtext_add(const char *path);

static double wide(const char *family, int32_t weight) {
  int32_t face = vtext_find(family, weight, 0), glyph = -1;
  vtext_run run = {.length = 1, .face = face, .size = 100};
  vtext_layout *l = vtext_layout_new("m", 1, &run, 1, "", (vtext_options){.tab = 50});
  vtext_glyph g[4];
  vtext_place p[4];
  vtext_line lines[2];
  if (vtext_layout_info(l).glyphs == 1) vtext_layout_copy(l, g, p, lines), glyph = g[0].glyph;
  vtext_layout_free(l);
  return face < 0 || glyph < 0 ? -1 : (double)p[0].advance;
}
static void check_added(void) {
#define HOLDS(what) if (!(what)) wrong = 1, printf("line %d: not %s\n", __LINE__, #what)
  HOLDS(vtext_find("Velvet Test Colour", 400, 0) == -1);
  HOLDS(vtext_add("tests/fonts/none.ttf") == 0);
  HOLDS(vtext_add("tests/fonts/ORIGIN.md") == 0);
  HOLDS(vtext_add("tests/fonts/Rubik.ttf") == 1);
  HOLDS(vtext_add("tests/linux/colour.ttf") == 1);
  int32_t rubik = vtext_find("Rubik", 400, 0);
  HOLDS(rubik >= 0 && vtext_find("rubik", 400, 0) == rubik);
  HOLDS(vtext_add("tests/fonts/Rubik.ttf") == 1 && vtext_find("Rubik", 400, 0) == rubik);
  // Any weight on its axis, not only those it has names for.
  double light = wide("Rubik", 300), odd = wide("Rubik", 650), bold = wide("Rubik", 700), black = wide("Rubik", 900);
  HOLDS(light > 0 && light < odd && odd < bold && bold < black);
  HOLDS(vtext_find("Rubik", 650, 0) != vtext_find("Rubik", 700, 0));
  HOLDS(vtext_find("No Such Family", 400, 0) == -1);
  HOLDS(vtext_find("", 400, 0) != rubik);
  // Also from another folder.
  char here[1024];
  HOLDS(getcwd(here, sizeof here) && !chdir("/"));
  HOLDS(vtext_find("Rubik", 555, 0) >= 0);
  HOLDS(!chdir(here));
  // The system's are still found.
  HOLDS(vtext_find(vt_face_at(vtext_find("sans-serif", 400, 0))->draws->family_name, 400, 0) >= 0);
}

// Which face shows the grapheme, by what the text's own has.
static int32_t face_of_text_in(const char *text, int32_t face, const char *language) {
  vtext_run run = {.length = length_of(text), .face = face, .size = 16};
  vtext_layout *l = vtext_layout_new(text, (int64_t)strlen(text), &run, 1, language, (vtext_options){.tab = 50});
  vtext_glyph g[16] = {{.face = -1}};
  vtext_place p[16];
  vtext_line lines[2];
  if (vtext_layout_info(l).glyphs <= 16) vtext_layout_copy(l, g, p, lines);
  vtext_layout_free(l);
  return g[0].face;
}
static int32_t face_of_text(const char *text, int32_t face) { return face_of_text_in(text, face, ""); }
static void check_fallback(void) {
  HOLDS(vtext_add("tests/linux/letters.ttf") == 1);
  int32_t own = vtext_find("Velvet Test Letters", 400, 0), emoji = vtext_find("emoji", 400, 0);
  HOLDS(own >= 0 && emoji >= 0 && own != emoji);
  // An emoji of the font's own; the system's when the text asks for it, but only if that has the character.
  HOLDS(face_of_text("😀", own) == own);
  HOLDS(face_of_text("😀\uFE0F", own) == emoji);
  HOLDS(face_of_text("😀\uFE0E", own) == own);
  HOLDS(face_of_text("a\uFE0F", own) == own);
  HOLDS(face_of_text("🎉", own) == emoji);
  // An accent apart from its letter, which the font has as one.
  HOLDS(face_of_text("e\u0301", own) == own);
  HOLDS(face_of_text("a\u0301", own) != own);
}

// The user's language as the environment has it, though nobody called `setlocale`.
static char asked_language[32];
static __typeof__(vt_hb_language_from_string) real_language;
static hb_language_t language_asked(const char *name, int length) {
  snprintf(asked_language, sizeof asked_language, "%.*s", length < 0 ? (int)strlen(name) : length, name);
  return real_language(name, length);
}
extern _Atomic(hb_language_t) vt_users_language;
static void check_language(void) {
  hb_language_t before = vt_users_language;
  vt_users_language = NULL;
  real_language = vt_hb_language_from_string;
  vt_hb_language_from_string = language_asked;
  setenv("LANG", "ja_JP.UTF-8", 1);
  unsetenv("LC_CTYPE");
  unsetenv("LC_ALL");
  face_of_text("a", 0);
  HOLDS(!strcmp(asked_language, "ja_JP"));
  // The next text doesn't look again.
  asked_language[0] = 0;
  face_of_text("a", 0);
  HOLDS(!asked_language[0]);
  vt_users_language = NULL;
  setenv("LC_CTYPE", "", 1);
  setenv("LC_ALL", "sr@latin", 1);
  face_of_text("a", 0);
  HOLDS(!strcmp(asked_language, "sr"));
  // Nor is a text's own language taken for the user's.
  face_of_text_in("a", 0, "ko");
  HOLDS(!strcmp(asked_language, "ko"));
  HOLDS(vt_users_language == real_language("sr", -1));
  unsetenv("LC_ALL");
  vt_users_language = before;
  vt_hb_language_from_string = real_language;
}

// Rules for hyphens stay, whatever other language is asked for between; not more than a few.
static int loads, frees;
static __typeof__(x_hnj_hyphen_load) real_load;
static __typeof__(x_hnj_hyphen_free) real_free;
static HyphenDict *count_load(const char *file) { return loads++, real_load(file); }
static void count_free(HyphenDict *d) { frees++, real_free(d); }
static void check_hyphens(void) {
  HOLDS(mkdtemp(hyphen_folder) != NULL);
  char file[128];
  static const char *const names[] = {"de_DE", "xa", "xb", "xc", "xd", "xe", "xf", "xg", "xh"};
  for (int i = 0; i < 9; i++) {
    snprintf(file, sizeof file, "%s/hyph_%s.dic", hyphen_folder, names[i]);
    FILE *f = fopen(file, "w");
    fprintf(f, "UTF-8\nLEFTHYPHENMIN 1\nRIGHTHYPHENMIN 1\n%s\n", i ? "b1a" : "a1b");
    fclose(f);
  }
  // The countries' files are links to one, as Debian has them.
  snprintf(file, sizeof file, "%s/hyph_de_AT.dic", hyphen_folder);
  HOLDS(!symlink("hyph_de_DE.dic", file));
  if (!vtext_hyphenates("de")) {
    wrong = 1, puts("hyphens: this machine has no libhyphen");
  } else {
    real_load = x_hnj_hyphen_load;
    real_free = x_hnj_hyphen_free;
    x_hnj_hyphen_load = count_load;
    x_hnj_hyphen_free = count_free;
    static const uint16_t word[] = {'a', 'b', 'a'};
    for (int i = 0; i < 3; i++) {
      uint8_t german[4] = {0}, other[4] = {0};
      vtext_marks(word, 3, i == 1 ? "de-AT" : "de", VTEXT_HYPHEN, german);
      vtext_marks(word, 3, "xa", VTEXT_HYPHEN, other);
      HOLDS(german[1] == VTEXT_HYPHEN && !german[2] && other[2] == VTEXT_HYPHEN && !other[1]);
    }
    HOLDS(loads == 1 && !frees);
    for (int i = 2; i < 9; i++) HOLDS(vtext_hyphenates(names[i]));
    HOLDS(loads == 8 && frees == 1 && vtext_hyphenates("de") && loads == 9 && frees == 2);
    HOLDS(!vtext_hyphenates("qq") && loads == 9);
  }
  for (int i = 0; i < 9; i++) {
    snprintf(file, sizeof file, "%s/hyph_%s.dic", hyphen_folder, names[i]);
    unlink(file);
  }
  snprintf(file, sizeof file, "%s/hyph_de_AT.dic", hyphen_folder);
  unlink(file);
  rmdir(hyphen_folder);
}

// A system whose first choice for a kind is a font of pictures: the next one is taken.
// (And one whose first choice for letters is the emoji font, `emoji`: not for what is to be plain.)
static bool check_dots(const char *emoji) {
  char dots[] = "/tmp/velvet-dots-XXXXXX", file[128], here[1024];
  if (!mkdtemp(dots) || !getcwd(here, sizeof here)) return false;
  snprintf(file, sizeof file, "%s/dots.bdf", dots);
  FILE *f = fopen(file, "w");
  fputs("STARTFONT 2.1\nFONT -velvet-Velvet Dots-Medium-R-Normal--8-80-75-75-C-80-ISO10646-1\nSIZE 8 75 75\n"
        "FONTBOUNDINGBOX 8 8 0 0\nSTARTPROPERTIES 3\nFAMILY_NAME \"Velvet Dots\"\nFONT_ASCENT 8\nFONT_DESCENT 0\n"
        "ENDPROPERTIES\nCHARS 1\nSTARTCHAR A\nENCODING 65\nSWIDTH 1000 0\nDWIDTH 8 0\nBBX 8 1 0 0\nBITMAP\nFF\nENDCHAR\n"
        "ENDFONT\n", f);
  fclose(f);
  snprintf(file, sizeof file, "%s/emoji.ttf", dots);
  if (symlink(emoji, file)) puts("no link to the emoji font");
  char conf[128];
  snprintf(conf, sizeof conf, "%s/fonts.conf", dots);
  f = fopen(conf, "w");
  fprintf(f, "<?xml version=\"1.0\"?><fontconfig><dir>%s</dir><dir>%s/tests</dir><cachedir>%s/cache</cachedir>"
             "<alias binding=\"same\"><family>monospace</family><prefer><family>Velvet Dots</family></prefer></alias>"
             "<alias binding=\"same\"><family>sans-serif</family><prefer><family>Noto Color Emoji</family></prefer></alias>"
             // As every system has it (90-synthetic.conf): what is to be made bolder or slanted is called bold and slanted.
             "<match target=\"font\"><test name=\"weight\" compare=\"less_eq\"><const>medium</const></test>"
             "<test target=\"pattern\" name=\"weight\" compare=\"more_eq\"><const>bold</const></test>"
             "<edit name=\"embolden\"><bool>true</bool></edit>"
             "<edit name=\"weight\" mode=\"assign\"><const>bold</const></edit></match>"
             "<match target=\"font\"><test name=\"slant\"><const>roman</const></test>"
             "<test target=\"pattern\" name=\"slant\" compare=\"not_eq\"><const>roman</const></test>"
             "<edit name=\"matrix\" mode=\"assign\"><times><name>matrix</name>"
             "<matrix><double>1</double><double>0.2</double><double>0</double><double>1</double></matrix></times></edit>"
             "<edit name=\"slant\" mode=\"assign\"><const>oblique</const></edit></match>"
             "</fontconfig>", dots, here, dots);
  fclose(f);
  setenv("FONTCONFIG_FILE", conf, 1);
  int32_t black = vtext_find("Rubik", 900, 0), face = vtext_find("monospace", 400, 0); // not just any that is there already
  bool drawn = black >= 0 && face != black && vt_face_at(face);
  int32_t plain = face_of_text("😀\uFE0E", black), colored = face_of_text("😀", black);
  if (!strstr(vt_face_at(plain)->key, "letters.ttf") || !strstr(vt_face_at(colored)->key, "emoji.ttf"))
    wrong = 1, printf("a plain emoji is from %s, one in colour from %s\n", vt_face_at(plain)->key, vt_face_at(colored)->key);
  for (int32_t weight = 400; weight <= 900; weight += 100) {
    for (int32_t italic = 0; italic < 2; italic++) {
      // By its name, and as the one that has what another lacks.
      int32_t named = vtext_find("Velvet Test Letters", weight, italic);
      int32_t lent = face_of_text("😀\uFE0E", vtext_find("Rubik", weight, italic));
      for (int k = 0; k < 2; k++) {
        const vt_face *f = vt_face_at(k ? lent : named);
        if (strstr(f->key, "letters.ttf") && f->bold == (weight >= 600) && f->slanted == italic) continue;
        wrong = 1;
        printf("weight %d, italic %d, %s: %s\n", weight, italic, k ? "lent" : "named", f->key);
      }
    }
  }
  // A made-up bold: upright strokes are heavier by a 24th of the size, level ones by half of that, above and below alike.
  int32_t thin = vtext_find("Velvet Test Letters", 400, 0), bold = vtext_find("Velvet Test Letters", 700, 0);
  int32_t letter = 1; // an "a"
  vtext_image was = vtext_picture(thin, 480, letter, 1, 0), is = vtext_picture(bold, 480, letter, 1, 0);
  int32_t up = was.top - is.top, down = is.top + is.height - was.top - was.height, wider = is.width - was.width;
  if (abs(up - 5) > 1 || abs(down - 5) > 1 || abs(wider - 20) > 1)
    wrong = 1, printf("bold goes %d up, %d down and %d to the side\n", up, down, wider);
  if (!drawn) printf("the font for monospace is %s\n", vt_face_at(face) ? vt_face_at(face)->key : "none");
  // Is it the first choice at all?
  FcPattern *p = FcPatternCreate();
  FcPatternAddString(p, FC_FAMILY, (const FcChar8 *)"monospace");
  FcConfigSubstitute(NULL, p, FcMatchPattern);
  FcDefaultSubstitute(p);
  FcResult result;
  FcPattern *first = FcFontMatch(NULL, p, &result);
  FcChar8 *path = NULL;
  bool tried = first && FcPatternGetString(first, FC_FILE, 0, &path) == FcResultMatch && strstr((char *)path, "dots.bdf");
  if (!tried) printf("fontconfig's first choice was %s\n", path ? (char *)path : "none");
  char all[160];
  snprintf(all, sizeof all, "rm -r %s", dots);
  return !system(all) && drawn && tried && !wrong;
}

// colour.ttf, made for this: a drawing for each way to go on (pad, repeat, reflect) of four gradients, one more, the 28 ways
// to blend, one that is turned, one in the text's colour. Three pixels of each, as they came out when all but the sweep
// gradients had been compared with HarfBuzz's own hb-view; RRGGBBAA, at (30, -30), (10, -55) and (52, -10) of 100 pixels an em.
static const uint32_t painted[][3] = {
#include "colour.inc"
};
static void check_painted(void) {
  static const int32_t places[3][2] = {{30, -30}, {10, -55}, {52, -10}};
  int32_t face = vtext_find("Velvet Test Colour", 400, 0);
  for (size_t k = 0; k < sizeof painted / sizeof *painted; k++) {
    vtext_image i = vtext_picture(face, 100, (int32_t)k + 5, 1, 0);
    uint8_t *pixels = calloc((size_t)i.width * (size_t)i.height + 1, 4);
    vtext_pixels(face, 100, (int32_t)k + 5, 1, 0, i, pixels);
    uint32_t is[3];
    bool same = true;
    for (int n = 0; n < 3; n++) {
      int32_t x = places[n][0] - i.left, y = places[n][1] - i.top;
      const uint8_t *at = x >= 0 && y >= 0 && x < i.width && y < i.height ? pixels + (y * i.width + x) * 4 : (const uint8_t[4]){0};
      is[n] = (uint32_t)at[0] << 24 | (uint32_t)at[1] << 16 | (uint32_t)at[2] << 8 | at[3];
      for (int c = 0; c < 4; c++) same = same && abs(at[c] - (int)(painted[k][n] >> (24 - 8 * c) & 0xFF)) <= 3;
    }
    if (show) printf("    {0x%08X, 0x%08X, 0x%08X},\n", is[0], is[1], is[2]);
    else if (!same) wrong = 1, printf("drawing %d: %08X %08X %08X\n", (int)k, is[0], is[1], is[2]);
    free(pixels);
  }
}

// A session bus that takes a connection and never says a word.
static char folder[] = "/tmp/velvet-bus-XXXXXX";
static struct sockaddr_un at = {.sun_family = AF_UNIX};
static void deaf_bus(void) {
  char address[160];
  if (!mkdtemp(folder)) return;
  snprintf(at.sun_path, sizeof at.sun_path, "%s/bus", folder);
  snprintf(address, sizeof address, "unix:path=%s", at.sun_path);
  int s = socket(AF_UNIX, SOCK_STREAM, 0);
  if (bind(s, (struct sockaddr *)&at, sizeof at) || listen(s, 4)) puts("no socket");
  setenv("DBUS_SESSION_BUS_ADDRESS", address, 1);
}
static void no_bus(void) { unlink(at.sun_path), rmdir(folder); }

// The same font with a drawing whose right edge is left of its left one, as a damaged file may say.
static void check_damaged(void) {
  static uint8_t font[1 << 16];
  FILE *from = fopen("tests/linux/colour.ttf", "rb");
  size_t size = from ? fread(font, 1, sizeof font, from) : 0;
  if (from) fclose(from);
  HOLDS(size > 3372 && font[3372] == 0x03);
  font[3372] = 0xFF; // the high byte of the first clip box's right edge
  static const char is[] = "\0V\0e\0l\0v\0e\0t", to[] = "\0B\0r\0o\0k\0e\0n";
  for (uint8_t *at = font; (at = memmem(at, size - (size_t)(at - font), is, sizeof is - 1));) memcpy(at, to, sizeof to - 1);
  char path[] = "/tmp/velvet-damaged-XXXXXX";
  int file = mkstemp(path);
  HOLDS(file >= 0 && write(file, font, size) == (ssize_t)size);
  if (file >= 0) close(file);
  HOLDS(vtext_add(path) == 1);
  int32_t face = vtext_find("Broken Test Colour", 400, 0);
  HOLDS(face >= 0);
  // Nothing to draw, or something with room for its clear edge.
  vtext_image i = vtext_picture(face, 16, 5, 1, 0);
  HOLDS(!i.width || (i.width > 2 && i.height > 2));
  HOLDS(vtext_picture(face, 16, 6, 1, 0).width > 2);
  // Whatever picture it is asked for.
  uint8_t pixels[64] = {0};
  for (int32_t side = 0; side < 3; side++) vt_paint(vt_face_at(face), 6, 16, (vtext_image){.width = side, .height = 3, .color = 1}, pixels, side * 4);
  unlink(path);
}

int main(int count, char **words) {
  if (count > 1 && !strcmp(words[1], "deaf")) { // the first text comes all the same
    deaf_bus();
    alarm(20);
    bool fails = vtext_face("", 400, 0) < 0 || vt_desktop_font()[0];
    no_bus();
    return fails;
  }
  if (count > 1 && !strcmp(words[1], "emoji")) { // where that font is
    const char *key = vt_face_at(vtext_find("emoji", 400, 0))->key;
    printf("%.*s", (int)strcspn(key, ":"), key);
    return 0;
  }
  if (count > 2 && !strcmp(words[1], "dots")) return !check_dots(words[2]);
  if (count > 1 && !strcmp(words[1], "show")) { // writes colour.inc anew
    show = true;
    vtext_add("tests/linux/colour.ttf");
    check_painted();
    return 0;
  }
  without = count > 1 && !strcmp(words[1], "without");
  check("abc אבג def", "0 1 2 3 6 5 4 7 8 9 10 ", "711371137113");
  check("אב 12 גד", "7 6 5 3 4 2 1 0 ", "713713713");
  check("שלום! abc", "6 7 8 5 4 3 2 1 0 ", "7111337113");
  check("שלום 12-34 x", "11 10 5 6 7 8 9 4 3 2 1 0 ", "7111371371373");
  check("مرحبا 12-34 3.5", "12 13 14 11 9 10 8 6 7 5 4 3 2 1 0 ", NULL);
  // The space a line ends with has the paragraph's direction.
  width = 1; // a letter a line, the space after it too
  check("x אב גד", "0 1 2 3 4 5 6 ", NULL);
  width = 0;
  // A mark for a direction holds the space before it.
  check("אab \u200E", "1 2 3 0 ", NULL);
  // What common code sees to, as systems differ: Thai's and Lao's AM with its letter, and nothing goes with a control.
  check_graphemes("กำx", "1011");
  check_graphemes("ນຳx", "1011");
  check_graphemes("\u200b\u0301x", "1111");
  check_graphemes("\r\n\u0301x", "10111");
  check_joined();
  check_added();
  check_painted();
  check_damaged();
  check_fallback();
  check_language();
  check_hyphens();
  // The name as it is, and how it gets shorter while no font has it.
  static const char *const said[][2] = {{"Cantarell 11", "Cantarell"}, {"Arial Black 10", "Arial Black|Arial"},
                                        {"Noto Sans Semi-Bold Italic 10.5", "Noto Sans Semi-Bold Italic|Noto Sans Semi-Bold|Noto Sans"},
                                        {"Noto Sans,10,-1,5,50,0,0,0,0,0", "Noto Sans"}, {"Source Sans 3 11", "Source Sans 3"},
                                        {"Bold", "Bold"}, {"Gothic720", "Gothic720"}, {"", ""}};
  for (size_t i = 0; i < sizeof said / sizeof *said; i++) {
    char family[VT_FAMILY], all[256] = "";
    vt_family_in(said[i][0], family, sizeof family);
    do sprintf(all + strlen(all), "%s%s", all[0] ? "|" : "", family);
    while (vt_less_style(family));
    if (strcmp(all, said[i][1])) wrong = 1, printf("\"%s\" is the font %s\n", said[i][0], all);
  }
  if (icu() == without) wrong = 1, puts("ICU: this machine has none, or it was found all the same");
  static const double sizes[] = {0.7, 9, 16, 300};
  for (int i = 0; i < 4; i++) {
    check_picture("g", sizes[i], false);
    check_picture("🎉", sizes[i], true);
  }
  return wrong;
}
