// text (internal): what native/win promises with the fonts that every Windows has, and no test in Velt can see.
// win.test.velt builds and runs it. Prints what doesn't hold, and gives 1.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../native/common.h"
#include "../../native/text.h"

void vtext_glyphs_of(int32_t face, const uint32_t *characters, int32_t count, uint16_t *glyphs);  // native/win/win.h

static int wrong;
static void check(bool holds, const char *what) {
  if (holds) return;
  wrong = 1;
  puts(what);
}

// A text's glyphs, all its lines after each other.
enum { MOST = 64 };
typedef struct {
  int32_t count, lines;
  vtext_glyph glyph[MOST];
  vtext_place place[MOST];
  vtext_line line[MOST];
  double width;
} shaped;
typedef struct {
  const char *family, *language;
  float spacing;
  double width;     // of its lines; 0: one line
  int32_t bold_at;  // from this unit on it is bold; 0: none is
  int32_t direction;
} look;
static shaped shape(const char *text, look o) {
  shaped s = {0};
  int32_t length;
  free(vtext_utf16(text, (int64_t)strlen(text), &length));
  const char *family = o.family ? o.family : "";
  vtext_run runs[2] = {{.length = o.bold_at ? o.bold_at : length, .face = vtext_face(family, 400, 0), .size = 16, .spacing = o.spacing},
                       {.length = length - o.bold_at, .face = vtext_face(family, 700, 0), .size = 16, .spacing = o.spacing}};
  vtext_layout *l = vtext_layout_new(text, (int64_t)strlen(text), runs, o.bold_at ? 2 : 1, o.language ? o.language : "",
                                     (vtext_options){.tab = 50, .wrap = 1, .width = o.width, .direction = o.direction});
  vtext_info i = vtext_layout_info(l);
  if (i.glyphs <= MOST && i.lines <= MOST) {
    vtext_layout_copy(l, s.glyph, s.place, s.line);
    s.count = i.glyphs;
    s.lines = i.lines;
  }
  for (int32_t k = 0; k < s.count; k++) s.width += (double)s.place[k].advance;
  vtext_layout_free(l);
  return s;
}
static int32_t glyph_at(const shaped *s, int32_t cluster) {
  for (int32_t k = 0; k < s->count; k++) {
    if (s->glyph[k].cluster == cluster) return s->glyph[k].glyph;
  }
  return -1;
}

static void check_order(const char *text, double width, const char *order) {
  shaped s = shape(text, (look){.width = width});
  char seen[256] = "";
  for (int32_t k = 0; k < s.count; k++) sprintf(seen + strlen(seen), "%d ", s.glyph[k].cluster);
  if (!strcmp(seen, order)) return;
  wrong = 1;
  printf("%s: %s, not %s\n", text, seen, order);
}

static void check_fonts(void) {
  int32_t ui = vtext_find("", 400, 0);
  check(vtext_find("segoe ui", 400, 0) == ui, "the system's font by its name is another face");
  check(vtext_find("Segoe UI Semibold", 400, 0) == -1, "a member's name is a family's");
  check(vtext_find("Segoe UI", 600, 0) != ui, "a weight has no face of its own");
  // It has an axis for the weight, and a few named steps on it.
  int32_t a = vtext_find("Bahnschrift", 450, 0), b = vtext_find("Bahnschrift", 460, 0);
  check(a >= 0 && b >= 0 && a != b, "a font with an axis has only its named weights");
  vtext_metrics m = vtext_face_metrics(ui, 1000);
  check(fabs(m.ascent - 1079.1) < 0.1 && fabs(m.descent - 251) < 0.1, "metrics aren't the font's");
}

int32_t vtext_add(const char *path);

static void check_files(void) {
  check(vtext_find("Rubik", 400, 0) == -1, "this machine has Rubik itself: the checks of files say nothing");
  check(!vtext_add("tests/fonts/none.ttf") && !vtext_add("tests/fonts/ORIGIN.md"), "what is no font is taken for one");
  check(vtext_add("tests/fonts/Rubik.ttf") == 1, "a font's file isn't taken");
  int32_t a = vtext_find("Rubik", 400, 0), b = vtext_find("rubik", 455, 0), c = vtext_find("Rubik", 456, 0);
  check(a >= 0 && b >= 0 && c >= 0 && a != b && b != c, "a file's font isn't there at every weight");
  check(vtext_find("Rubik Light", 400, 0) == -1, "a file's member is a family");
  check(vtext_add("tests\\fonts/../fonts/Rubik.ttf") == 1 && vtext_find("Rubik", 400, 0) == a, "a file twice is two fonts");
  check(shape("xffi", (look){.family = "Rubik"}).glyph[0].face == a, "a file's font isn't used");
  double thin = shape("mmmm", (look){.family = "Rubik"}).width;
  check(vtext_face_metrics(c, 16).ascent == vtext_face_metrics(a, 16).ascent && thin > 20, "a file's font has no metrics");
}

static void check_joined(void) {
  const char *word = "مرحبا", *four = "بببب";
  shaped whole = shape(word, (look){0}), apart = shape(word, (look){.width = 1});
  check(apart.lines == 5, "a letter a line isn't");
  for (int32_t k = 0; k < 5; k++) check(glyph_at(&whole, k) == glyph_at(&apart, k), "letters at a line's end don't join");
  // Of four letters, the second is joined on both sides, in whichever font the third is.
  whole = shape(four, (look){0});
  apart = shape(four, (look){.bold_at = 2});
  check(glyph_at(&apart, 1) == glyph_at(&whole, 1), "letters don't join across fonts");
  shaped sooner = shape(four, (look){.bold_at = 1});
  check(glyph_at(&apart, 2) == glyph_at(&sooner, 2), "letters don't join what is before them in another font");
  check(apart.count == 4, "a joiner's glyph is left");
  check(glyph_at(&whole, 1) != glyph_at(&whole, 3), "a letter at a word's end looks as one inside");
  // An accent between them changes nothing.
  shaped accent = shape("بَب", (look){.bold_at = 2});
  sooner = shape("بَب", (look){.bold_at = 1});
  check(glyph_at(&accent, 2) == glyph_at(&sooner, 2), "an accent keeps letters from joining");
  // The first alone has room on its right.
  check(fabs(shape(four, (look){.spacing = 5}).width - whole.width - 5) < 0.01, "letters that join are spaced");
  shaped mark = shape("بَّ", (look){0});
  bool raised = false;
  for (int32_t k = 0; k < mark.count; k++) raised = raised || mark.glyph[k].dy != 0;
  check(raised, "marks lie at the base line");
}

static void check_ligatures(void) {
  look calibri = {.family = "Calibri"};
  check(shape("xffi", calibri).count == 2, "a font's ligature isn't used");
  shaped parted = shape("xffi", (look){.family = "Calibri", .width = 13});
  check(parted.lines == 2 && parted.line[0].end == 2 && glyph_at(&parted, 1) > 0 && glyph_at(&parted, 2) > 0,
        "a line's end inside a ligature loses letters");
  check(shape("xffi", (look){.family = "Calibri", .spacing = 1}).count == 4, "spaced letters form a ligature");
}

static void check_fallback(void) {
  shaped ja = shape("日本語の、", (look){.language = "ja"}), zh = shape("日本語の、", (look){.language = "zh-Hans"});
  check(ja.count == 5 && zh.count == 5 && ja.glyph[0].face != zh.glyph[0].face, "ideographs have one shape in all languages");
  for (int32_t k = 1; k < ja.count; k++) check(ja.glyph[k].face == ja.glyph[0].face, "Japanese is of several fonts");
  int32_t emoji = vtext_find("emoji", 400, 0);
  shaped key = shape("1️⃣", (look){0}), heart = shape("❤️", (look){0});
  check(key.count == 1 && key.glyph[0].face == emoji, "a digit on a key isn't a picture");
  check(heart.count == 1 && heart.glyph[0].face == emoji, "a heart asked for as a picture isn't one");
  shaped lost = shape("\xEE\x80\x80", (look){0}); // U+E000
  check(lost.count == 1 && lost.glyph[0].glyph == 0 && lost.glyph[0].face == vtext_find("", 400, 0), "what no font has");
  // A picture of several parts is the same picture in a text from right to left.
  shaped family = shape("👨‍👩‍👧‍👦", (look){.direction = VTEXT_LEFT_TO_RIGHT}), turned = shape("👨‍👩‍👧‍👦", (look){.direction = VTEXT_RIGHT_TO_LEFT});
  check(family.count > 1 && family.count == turned.count, "a family is one glyph, or its parts differ");
  for (int32_t k = 0; k < family.count; k++) {
    check(family.glyph[k].glyph == turned.glyph[k].glyph && family.place[k].advance == turned.place[k].advance,
          "a picture's parts are turned round");
  }
}

// A letter written as two characters is of the text's own font where that has the letter, though not the accent; what follows
// an emoji says how it is to be seen, in any font.
static void check_one_face(void) {
  look impact = {.family = "Impact"};
  int32_t own = vtext_find("Impact", 400, 0), emoji = vtext_find("emoji", 400, 0);
  shaped parted = shape("xe\xCC\x81x", impact), whole = shape("x\xC3\xA9x", impact);
  uint32_t accent = 0x301;
  uint16_t glyph;
  vtext_glyphs_of(own, &accent, 1, &glyph);
  check(!glyph, "Impact has the accent now: another font is needed here");
  check(parted.count == 3 && whole.count == 3, "a letter and its accent are two glyphs");
  for (int32_t k = 0; k < parted.count; k++) check(parted.glyph[k].face == own, "an accent takes its letter to another font");
  check(glyph_at(&parted, 1) == glyph_at(&whole, 1), "a letter of two characters isn't as that of one");
  static const char *families[] = {"", "emoji", "Impact"};
  for (int i = 0; i < 3; i++) {
    look in = {.family = families[i]};
    shaped picture = shape("\xE2\x9D\xA4\xEF\xB8\x8F", in), plain = shape("\xE2\x9D\xA4\xEF\xB8\x8E", in);
    check(picture.count == 1 && picture.glyph[0].face == emoji, "a heart asked for as a picture isn't one");
    // A text that is set in the emoji's font stays in it.
    check(plain.count == 1 && (plain.glyph[0].face == emoji) == (i == 1), "a heart asked for as a plain shape isn't one");
    check(plain.glyph[0].glyph, "a heart asked for as a plain shape is none");
  }
  // The emoji's font has the heart, but not the accent on it.
  shaped both = shape("\xE2\x9D\xA4\xEF\xB8\x8F\xCC\x81", (look){0});
  check(both.count > 0, "a heart with an accent is nothing");
  for (int32_t k = 0; k < both.count; k++) check(both.glyph[k].glyph, "an emoji's font is taken that lacks a part");
}

// A picture is clear all round, in colour no more than its alpha, and drawn alike with room after each row.
static void check_picture(const char *text, double size, bool color) {
  shaped s = shape(text, (look){0});
  for (int32_t quarter = 0; quarter < 4; quarter++) {
    vtext_image i = vtext_picture(s.glyph[0].face, size, s.glyph[0].glyph, 1.5, quarter);
    size_t bytes = i.color ? 4 : 1, row = (size_t)i.width * bytes, all = row * (size_t)i.height;
    size_t high = (size_t)i.height, longer = row + 5;
    uint8_t *pixels = calloc(all + 1, 1), *other = calloc(longer * high + 1, 1);
    long edge = 0, inside = 0, over = 0;
    int32_t drawn = vtext_pixels(s.glyph[0].face, size, s.glyph[0].glyph, 1.5, quarter, i, pixels);
    for (size_t k = 0; k < all; k++) {
      size_t x = k % row / bytes, y = k / row;
      if (!x || !y || x + 1 == (size_t)i.width || y + 1 == high) edge += pixels[k];
      inside += pixels[k];
      if (i.color) over += pixels[k] > pixels[k / 4 * 4 + 3];
    }
    vtext_lock();
    vtext_draw(s.glyph[0].face, size, s.glyph[0].glyph, 1.5, quarter, i, other, (int64_t)longer);
    vtext_unlock();
    bool same = true;
    for (size_t y = 0; y < high; y++) same = same && !memcmp(pixels + y * row, other + y * longer, row);
    if (!drawn || edge || !inside || over || !same || i.color != color) {
      wrong = 1;
      printf("%s at %g: drawn %d, at its edge %ld, in it %ld, over its alpha %ld, color %d, with longer rows %s\n", text, size,
             drawn, edge, inside, over, i.color, same ? "the same" : "another");
    }
    free(pixels);
    free(other);
  }
}

// A language is whatever a program gives: one of any length is as one that isn't known.
static void check_language(void) {
  static char longest[100000];
  memset(longest, 'x', sizeof longest - 1);
  shaped s = shape("two words", (look){.language = longest, .width = 50});
  check(s.count == 9 && s.lines == 2, "a text of a language with a long name");
}

int main(void) {
  check_order("abc אבג def", 0, "0 1 2 3 6 5 4 7 8 9 10 ");
  check_order("אב 12 גד", 0, "7 6 5 3 4 2 1 0 ");
  check_order("שלום! abc", 0, "6 7 8 5 4 3 2 1 0 ");
  check_order("שלום 12-34 x", 0, "11 10 5 6 7 8 9 4 3 2 1 0 ");
  check_order("مرحبا 12-34 3.5", 0, "12 13 14 11 9 10 8 6 7 5 4 3 2 1 0 ");
  // Lines of a letter and the space after it, which has the paragraph's direction.
  check_order("x אב גד", 1, "0 1 2 3 4 5 6 ");
  // What an isolate holds doesn't say how a paragraph reads.
  static const uint16_t isolated[] = {0x2066, 'a', 0x2069, 0x5D0}, open[] = {0x2069, 'a', 0x5D0};
  check(vtext_reads_rtl(isolated, 4) && !vtext_reads_rtl(open, 3), "an isolate says how a paragraph reads");
  // DirectWrite itself draws none this large. As much of it is ink as of a small one.
  double share[2];
  for (int i = 0; i < 2; i++) {
    double size = i ? 1500 : 150;
    vtext_image b = vtext_picture(vtext_face("", 400, 0), size, shape("&", (look){0}).glyph[0].glyph, 1, 0);
    size_t n = (size_t)b.width * (size_t)b.height;
    uint8_t *pixels = calloc(n + 1, 1);
    vtext_pixels(vtext_face("", 400, 0), size, shape("&", (look){0}).glyph[0].glyph, 1, 0, b, pixels);
    double ink = 0;
    for (size_t k = 0; k < n; k++) ink += pixels[k];
    share[i] = ink / 255 / size / size;
    free(pixels);
  }
  check(share[0] > 0.1 && fabs(share[0] - share[1]) < 0.001, "a large glyph isn't as a small one");
  // Low, but too wide.
  check(vtext_picture(vtext_face("", 400, 0), 20000, shape("—", (look){0}).glyph[0].glyph, 1, 0).width == 0,
        "a picture is wider than there may be");
  check_fonts();
  check_files();
  check_joined();
  check_ligatures();
  check_fallback();
  check_one_face();
  check_language();
  static const double sizes[] = {0.7, 9, 16, 700};
  for (int i = 0; i < 4; i++) {
    check_picture("g", sizes[i], false);
    check_picture("🎉", sizes[i], true);
  }
  return wrong;
}
