// What a phone tells, without a system: links from before there is a window and those that are let go, and what is forgotten with a
// window (native/phone.c, native/queue.c); and that native/host.h is C by itself, whose numbers are those of vui.h. It says nothing
// when all is well. tests/chosen.test.velt builds it, with the compiler's checks of addresses where it has them.
#include "../native/host.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../native/phone.h"
#include "../native/touch.h"

// Each OS's.
void vui_wake(void *context) { (void)context; }
double vui_now(void) { return 1; }
int vui_has_input(const vui_window *w) { return w != NULL; }
static int looks;
void vui_os_paused(vui_window *w) { (void)w, looks++; }

static char fell[64];
static void falls(const char *message) { snprintf(fell, sizeof fell, "%s", message); }

static int failed;
#define IS(what) if (!(what)) failed = printf("FAILED line %d: %s\n", __LINE__, #what)

static char seen[1 << 16];
// Every event that waits, in words.
static const char *all(void) {
  size_t n = 0;
  seen[0] = 0;
  for (vui_event e = vui_next_event(); e.kind != VUI_NONE; e = vui_next_event()) {
    n += (size_t)snprintf(seen + n, sizeof seen - n, "%d:%d %.20s;", e.kind, e.a, e.text ? e.text : "");
  }
  return seen;
}

int main(void) {
  vui_window *a = (vui_window *)&looks, *b = (vui_window *)&failed; // only their addresses count
  // What is let go is said in the log, which is this one from here on; and the log never has the address.
  FILE *log = freopen("phone-log.tmp", "w+", stderr);
  if (!log) return printf("FAILED no log\n");

  vui_told_link(NULL, "first");
  vui_told_link(NULL, "");
  for (int i = 1; i < 20; i++) vui_told_link(NULL, "more-address");
  IS(!*all());
  vui_told_links(a);
  const char *told = all();
  int links = 0;
  for (const char *p = told; *p; p++) links += *p == ';';
  IS(links == 16);
  IS(!strncmp(told, "38:0 first;38:0 more-address;", 29));
  vui_told_links(a);
  IS(!*all());

  char *text = calloc(1, VUI_LINK_MOST + 2);
  memset(text, 'x', VUI_LINK_MOST);
  vui_told_link(a, text);
  IS(!strncmp(all(), "38:0 xxx", 8));
  text[VUI_LINK_MOST] = 'x';
  vui_told_link(a, text);
  IS(!*all());
  free(text);

  // The packed copy's name: a word that could be a folder's, told once. What isn't is let go, and the log doesn't repeat it.
  char long_one[66];
  memset(long_one, 'x', 65);
  long_one[65] = 0;
  IS(!vui_is_variant_name(long_one) && !vui_is_variant_name("") && !vui_is_variant_name("xxx/store") && !vui_is_variant_name("xxx store"));
  IS(!vui_is_variant_name("xxx.") && !vui_is_variant_name("st\xC3\xB6re"));
  long_one[64] = 0;
  IS(vui_is_variant_name(long_one) && vui_is_variant_name("Dev_1") && vui_is_variant_name("007") && vui_is_variant_name("staging-2"));
  // By keys, until a phone's host says otherwise.
  IS(!vui_types_on_screen());
  vui_told_types_on_screen(1);
  IS(vui_types_on_screen() == 1);
  vui_test_types_on_screen(0);
  IS(!vui_types_on_screen());
  // One that was packed and is no name is not "none": the program hears that it is wrong, and a right one after it comes too late.
  IS(!*vui_app_variant() && !vui_app_variant_wrong());
  vui_told_variant("xxx/store");
  IS(!*vui_app_variant() && vui_app_variant_wrong());
  vui_told_variant("store");
  IS(!*vui_app_variant() && vui_app_variant_wrong());

  // What the app said yes to: where no view says it nobody knows; one that is too long is nothing, and not a part of it; one after it comes too late.
  IS(!vui_app_allows());
  char names[VUI_ALLOWS_MOST + 2];
  memset(names, 'x', sizeof names - 1);
  names[sizeof names - 1] = 0;
  vui_told_allows(names);
  IS(!*vui_app_allows());
  vui_told_allows("camera");
  IS(!*vui_app_allows());

  // An app's own error: to nobody where nobody asked for it, as on a desktop; else to the one who did, and never a NULL.
  vui_failed("Error: before anybody");
  vui_failed("Error: and a second");
  IS(!*fell);
  vui_fails_by(falls);
  IS(!strcmp(fell, "Error: before anybody")); // (the first is the cause)
  *fell = 0;
  vui_fails_by(falls); // and it is told once
  IS(!*fell);
  vui_failed("Error: it fell");
  IS(!strcmp(fell, "Error: it fell"));
  vui_failed(NULL);
  IS(!*fell);
  vui_fails_by(NULL);
  vui_failed("nobody again");
  IS(!*fell);

  rewind(log);
  char line[256];
  int lines = 0;
  while (fgets(line, sizeof line, log)) {
    lines++;
    IS(!strstr(line, "address") && !strstr(line, "xxx"));
  }
  fclose(log);
  remove("phone-log.tmp");
  IS(lines == 9); // four links that were too many, and the long one; a variant that is no name, and the second telling; the same two of the yeses

  // A window's end forgets what was said of it: the next may have its address.
  vui_told_paused(a, 1);
  vui_told_paused(b, 1);
  IS(looks == 2);
  vui_window_set_takes_back(a, 1);
  vui_window_set_text_kind(a, VUI_KIND_MAIL, VUI_FIELD_SECRET);
  vui_told_covered(a, (double[]){1, 2, 3, 4, 5}, 0);
  int32_t flags;
  // A secret that is made now is a secret, also when only that is said.
  vui_window_set_text_kind(b, VUI_KIND_TEXT, VUI_FIELD_FRESH);
  IS(vui_text_kind(b, &flags) == VUI_KIND_TEXT && flags == (VUI_FIELD_FRESH | VUI_FIELD_SECRET));
  vui_window_set_text_kind(b, VUI_KIND_TEXT, 0);
  vui_forget(a);
  double covered[5];
  vui_window_covered(a, covered);
  IS(!vui_is_paused(a) && !vui_takes_back(a) && vui_text_kind(a, &flags) == VUI_KIND_TEXT && !flags && !covered[4]);
  IS(vui_is_paused(b));
  IS(!strcmp(all(), "34:1 ;"));
  // A frame is held back from the paused one only.
  vui_push((vui_event){.kind = VUI_FRAME, .window = b});
  vui_push((vui_event){.kind = VUI_FRAME, .window = a});
  IS(!strcmp(all(), "9:0 ;"));
  vui_told_paused(b, 0);
  IS(!strcmp(all(), "34:0 ;9:0 ;"));
  // Of many that nobody reads a "back" keeps its end.
  vui_window_set_takes_back(b, 1);
  for (int i = 0; i < 5000; i++) vui_push((vui_event){.kind = VUI_TEXT, .a = 'a', .window = b});
  vui_told_back(b, VUI_TOUCH_BEGIN, 0, 1);
  vui_told_back(b, VUI_TOUCH_END, 1, 1);
  told = all();
  IS(strlen(told) > 5 && !strcmp(told + strlen(told) - 6, "37:3 ;"));
  IS(!strstr(told, "37:1"));
  vui_forget(b);
  return failed != 0;
}
