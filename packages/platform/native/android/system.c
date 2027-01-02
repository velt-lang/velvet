// velvet/platform (internal), Android: the system's part of native/common and vui.h: the clock, the folder for settings, the user's wishes, links
// that go out, the clipboard. The window is native/phone/host.c's. What Android needs Java for is in Asks.java.
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../built_for.h"
#include "../common/common.h"
#include "../host.h"
#include "../link.h"
#include "../phone/windows.h"
#include "java.h"

static jclass asks; // for as long as the process
static jmethodID folder, wishes, text_scale, open_url, copy, paste;
static char *settings;

int vui_system_load(JNIEnv *e) {
  jclass c = (*e)->FindClass(e, "velvet/host/Asks");
  if (!c) return 0;
  asks = (*e)->NewGlobalRef(e, c);
  return (folder = (*e)->GetStaticMethodID(e, asks, "folder", "()Ljava/lang/String;")) &&
         (wishes = (*e)->GetStaticMethodID(e, asks, "wishes", "()J")) &&
         (text_scale = (*e)->GetStaticMethodID(e, asks, "textScale", "()F")) &&
         (open_url = (*e)->GetStaticMethodID(e, asks, "open", "(Ljava/lang/String;)Z")) &&
         (copy = (*e)->GetStaticMethodID(e, asks, "copy", "(Ljava/lang/String;)V")) &&
         (paste = (*e)->GetStaticMethodID(e, asks, "paste", "()Ljava/lang/String;"));
}
// Java threw something: what was asked has no answer. Its own words go into no log, as an address or a text of the user's can be in them.
static int threw(JNIEnv *e) {
  if (!(*e)->ExceptionCheck(e)) return 0;
  (*e)->ExceptionClear(e);
  vui_host_fault("velvet: Java refused what was asked of it");
  return 1;
}
void vui_system_begin(JNIEnv *e) {
  jstring s = (*e)->CallStaticObjectMethod(e, asks, folder);
  if (!threw(e)) settings = vui_utf8_of(e, s);
}
// (Java's own NewStringUTF takes another kind of UTF-8, and ends the process for an emoji.)
static jstring java_text(JNIEnv *e, const char *utf8) {
  char *valid = vui_valid(utf8);
  size_t bytes = strlen(valid), n = 0;
  jchar *to = malloc((bytes + 1) * sizeof *to);
  if (!to) abort();
  for (const unsigned char *c = (const unsigned char *)valid; *c;) {
    int more = *c < 0x80 ? 0 : *c < 0xE0 ? 1 : *c < 0xF0 ? 2 : 3;
    uint32_t at = more ? *c & (0x3Fu >> more) : *c;
    for (c++; more--; c++) at = at << 6 | (*c & 0x3F);
    if (at >= 0x10000) {
      to[n++] = (jchar)(0xD800 + ((at - 0x10000) >> 10));
      to[n++] = (jchar)(0xDC00 + ((at - 0x10000) & 0x3FF));
    } else {
      to[n++] = (jchar)at;
    }
  }
  jstring s = (*e)->NewString(e, to, (jsize)n);
  free(to);
  free(valid);
  return s;
}

double vui_now(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}
const char *vui_settings_folder(void) { return settings; }
int32_t vui_link_out(const char *url) {
  JNIEnv *e = vui_java();
  if (!e) return 0;
  jstring s = java_text(e, url);
  jboolean went = (*e)->CallStaticBooleanMethod(e, asks, open_url, s);
  (*e)->DeleteLocalRef(e, s);
  return !threw(e) && went;
}

static int64_t wished(void) {
  JNIEnv *e = vui_java();
  int64_t all = e ? (*e)->CallStaticLongMethod(e, asks, wishes) : 0xFFFFFFFF;
  return e && threw(e) ? 0xFFFFFFFF : all;
}
int32_t vui_os_built_for(void) { return VUI_FOR_ANDROID; }
int32_t vui_os_less_motion(void) { return wished() >> 32 & 1; }
int32_t vui_os_dark(void) { return wished() >> 33 & 1; }
int32_t vui_os_less_transparency(void) { return 0; } // no Android has a setting for it
int32_t vui_os_more_contrast(void) { return wished() >> 34 & 1; }
int32_t vui_os_accent(void) { return (int32_t)(uint32_t)wished(); }
double vui_os_text_scale(void) {
  JNIEnv *e = vui_java();
  double times = e ? (*e)->CallStaticFloatMethod(e, asks, text_scale) : 1;
  return e && threw(e) ? 1 : times;
}

static void set_clipboard(const char *text) {
  JNIEnv *e = vui_java();
  if (!e) return;
  jstring s = java_text(e, text);
  (*e)->CallStaticVoidMethod(e, asks, copy, s);
  (*e)->DeleteLocalRef(e, s);
  threw(e);
}
static void ask_clipboard(vui_window *w) {
  JNIEnv *e = vui_java();
  jstring s = e ? (*e)->CallStaticObjectMethod(e, asks, paste) : NULL;
  if (e && threw(e)) s = NULL;
  char *text = s ? vui_utf8_of(e, s) : NULL;
  if (s) (*e)->DeleteLocalRef(e, s);
  vui_told_clipboard(w->on, text);
  free(text);
}

int32_t vui_os_begin(void) { return 1; }
const vui_system *vui_os_system(void) {
  vui_phone_windows.set_clipboard = set_clipboard;
  vui_phone_windows.ask_clipboard = ask_clipboard;
  return &vui_phone_windows;
}
// The app is a library here, whose tasks get their turn in each call of the system's (phone/library.c): there is no loop to run.
void vui_run(vui_turn turn, void *context) {
  (void)turn; (void)context;
  vui_host_fault("velvet: vui_run on Android, where the system has the loop");
  abort();
}

// --- Not there yet: gamepads, which come as events of the view, and the screen reader.

void vui_os_pads_start(void) {}
void vui_os_pads_stop(void) {}
int32_t vui_os_pad_rumble(int32_t pad, double strong, double weak, double seconds) {
  (void)pad; (void)strong; (void)weak; (void)seconds;
  return 0;
}
void vui_test_reader(vui_window *w, int32_t on) { (void)w; (void)on; }
const char *vui_test_hears(vui_window *w) { (void)w; return ""; }
const char *vui_test_hears_boxes(vui_window *w) { (void)w; return ""; }
const char *vui_test_announced(vui_window *w) { (void)w; return ""; }
const char *vui_test_notices(vui_window *w) { (void)w; return ""; }
int32_t vui_test_ask(vui_window *w, int64_t id, int32_t ask, int32_t which, double x, double y, const char *text) {
  (void)w; (void)id; (void)ask; (void)which; (void)x; (void)y; (void)text;
  return 0;
}
int64_t vui_test_clipboard_changes(void) { return 0; }
