// Tests of copy.c, on any computer: cc -fsanitize=address,undefined copy.c copy_test.c && ./a.out
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../../packages/platform/native/ios/copy.h"

static int failed;
static void is(const char *what, const copy *c, const char *text, int64_t from, int64_t to, int64_t composed_from, int64_t composed_to) {
  char *has = copy_text(c, (span){c->start, copy_end(c)});
  if (strcmp(has, text) || c->selected.from != from || c->selected.to != to || c->composed.from != composed_from ||
      c->composed.to != composed_to) {
    printf("FAILED %s: \"%s\" %lld-%lld composed %lld-%lld\n", what, has, (long long)c->selected.from, (long long)c->selected.to,
           (long long)c->composed.from, (long long)c->composed.to);
    failed++;
  } else {
    printf("ok %s\n", what);
  }
  free(has);
}
static void same(const char *what, int64_t is, int64_t wanted) {
  printf(is == wanted ? "ok %s\n" : "FAILED %s: %lld for %lld\n", what, (long long)is, (long long)wanted);
  failed += is != wanted;
}

// The same by a slow way: each place by itself, in a text of single letters.
static void by_chance(void) {
  copy c = {.composed = {-1, -1}};
  char plain[4096] = "";
  copy_told(&c, "", 0, 0, 0);
  int64_t from = 0, to = 0, cf = -1, ct = -1;
  srand(7);
  for (int n = 0; n < 20000; n++) {
    int64_t long_now = (int64_t)strlen(plain);
    char more[8] = "";
    for (int i = rand() % 5; i > 0; i--) strcat(more, (char[]){(char)('a' + rand() % 26), 0});
    int64_t a = rand() % (long_now + 1), b = a + rand() % (long_now - a + 1);
    int what = rand() % 4;
    if (long_now > 200) what = 0, a = 0, b = long_now;
    if (what == 2) {
      copy_select(&c, (span){a, b});
      from = a, to = b;
    } else if (what == 3) {
      copy_settle(&c);
      cf = ct = -1;
    } else {
      if (what == 1 && cf >= 0) a = cf, b = ct;
      int64_t grown = (int64_t)strlen(more);
      span gone = what ? copy_compose(&c, more, (span){a, b}, (span){-1, -1}) : copy_type(&c, more, (span){a, b});
      if (gone.from != a || gone.to != b) failed++;
      char next[4096];
      snprintf(next, sizeof next, "%.*s%s%s", (int)a, plain, more, plain + b);
      strcpy(plain, next);
      from = to = a + grown;
      cf = what && grown ? a : -1, ct = what && grown ? to : -1;
    }
    char *has = copy_text(&c, (span){0, copy_end(&c)});
    if (strcmp(has, plain) || c.selected.from != from || c.selected.to != to || c.composed.from != cf || c.composed.to != ct) {
      printf("FAILED by chance, step %d\n", n);
      failed++;
      free(has);
      break;
    }
    free(has);
  }
  printf("ok 20000 steps by chance\n");
  copy_free(&c);
}

int main(void) {
  copy c = {.composed = {-1, -1}};
  same("the first text is another", copy_told(&c, "one two", 0, 7, 7), COPY_TEXT);
  same("the same again is the same", copy_told(&c, "one two", 0, 7, 7), COPY_SAME);
  same("another caret", copy_told(&c, "one two", 0, 3, 3), COPY_CARET);
  same("only asked", copy_against(&c, "one three", 0, 3, 3), COPY_TEXT);
  is("changes nothing", &c, "one two", 3, 3, -1, -1);
  copy_type(&c, "s", (span){3, 3});
  is("a letter", &c, "ones two", 4, 4, -1, -1);
  same("and the app says the same", copy_told(&c, "ones two", 0, 4, 4), COPY_SAME);
  copy_type(&c, "", (span){3, 4});
  is("a letter goes", &c, "one two", 3, 3, -1, -1);
  copy_compose(&c, "に", (span){-1, -1}, (span){1, 1});
  is("composed in the caret's place", &c, "oneに two", 4, 4, 3, 4);
  copy_compose(&c, "日本", (span){-1, -1}, (span){0, 2});
  is("another in its place, selected", &c, "one日本 two", 3, 5, 3, 5);
  same("the app has it too: it goes on", copy_told(&c, "one日本 two", 0, 3, 5), COPY_SAME);
  is("still composed", &c, "one日本 two", 3, 5, 3, 5);
  copy_settle(&c);
  is("settled", &c, "one日本 two", 3, 5, -1, -1);
  copy_compose(&c, "x", (span){0, 3}, (span){-1, -1});
  is("composed in place of a word", &c, "x日本 two", 1, 1, 0, 1);
  copy_compose(&c, "", (span){-1, -1}, (span){0, 0});
  is("given up", &c, "日本 two", 0, 0, -1, -1);
  copy_compose(&c, "y", (span){-1, -1}, (span){1, 1});
  same("the app refuses it", copy_told(&c, "日本 two", 0, 0, 0), COPY_TEXT);
  is("and nothing is composed", &c, "日本 two", 0, 0, -1, -1);
  copy_told(&c, "a😀b", 100, 103, 103);
  is("a part from 100 on", &c, "a😀b", 103, 103, -1, -1);
  same("no place in the middle of a letter", copy_place(&c, 102), 101);
  same("none before the part", copy_place(&c, 7), 100);
  same("none after it", copy_place(&c, 1000), 104);
  copy_type(&c, "", (span){101, 103});
  is("two units go together", &c, "ab", 101, 101, -1, -1);
  copy_told(&c, "a\xff\xed\xa0\x80z", 0, 0, 0);
  is("what is no UTF-8", &c, "a\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBDz", 0, 0, -1, -1);
  copy_free(&c);
  by_chance();
  printf(failed ? "%d FAILED\n" : "all well\n", failed);
  return failed != 0;
}
