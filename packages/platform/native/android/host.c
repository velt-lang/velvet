// velvet/platform (internal), Android: between Java (Native.java) and host.h. The one thing the app's library gives to the outside is
// JNI_OnLoad.
#include <android/log.h>
#include <android/looper.h>
#include <android/native_window_jni.h>
#include <errno.h>
#include <jni.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <sys/eventfd.h>
#include <sys/system_properties.h>
#include <unistd.h>

#include "../host.h"
#include "java.h"

static JavaVM *java;
static jclass native_class; // for as long as the process
static jmethodID woken;
static int bell = -1; // an eventfd: rung on any thread, heard by the first one's looper
static ANativeWindow *held;
static int over; // VUI_WANTS_END was said: nothing more is called
static int traced; // fingers are written into the log

void vui_host_fault(const char *line) { __android_log_write(ANDROID_LOG_ERROR, "velvet", line); }
void vui_host_failed(void) { abort(); }

// The next turn in whole milliseconds, never earlier than wanted.
static jlong packed(vui_next n) {
  over |= (n.wants & VUI_WANTS_END) != 0;
  double ms = n.due < 0 ? -1 : fmin(ceil(n.due * 1000), 1e9);
  return (jlong)((uint64_t)(uint32_t)(int32_t)ms << 32 | (uint32_t)n.wants);
}

// (Java's own GetStringUTFChars gives another kind, in which an emoji is six bytes.) Half a pair: U+FFFD.
char *vui_utf8_of(JNIEnv *e, jstring s) {
  jsize n = s ? (*e)->GetStringLength(e, s) : 0;
  jchar *in = malloc((size_t)(n + 1) * sizeof *in);
  char *out = malloc((size_t)n * 3 + 1), *o = out;
  if (!in || !out) abort();
  if (n) (*e)->GetStringRegion(e, s, 0, n, in);
  for (jsize i = 0; i < n; i++) {
    uint32_t c = in[i];
    if (c >= 0xD800 && c < 0xDC00 && i + 1 < n && in[i + 1] >= 0xDC00 && in[i + 1] < 0xE000)
      c = 0x10000 + ((c - 0xD800) << 10) + (in[++i] - 0xDC00u);
    else if (c >= 0xD800 && c < 0xE000)
      c = 0xFFFD;
    if (c < 0x80) {
      *o++ = (char)c;
    } else if (c < 0x800) {
      *o++ = (char)(0xC0 | c >> 6);
      *o++ = (char)(0x80 | (c & 63));
    } else if (c < 0x10000) {
      *o++ = (char)(0xE0 | c >> 12);
      *o++ = (char)(0x80 | (c >> 6 & 63));
      *o++ = (char)(0x80 | (c & 63));
    } else {
      *o++ = (char)(0xF0 | c >> 18);
      *o++ = (char)(0x80 | (c >> 12 & 63));
      *o++ = (char)(0x80 | (c >> 6 & 63));
      *o++ = (char)(0x80 | (c & 63));
    }
  }
  *o = 0;
  free(in);
  return out;
}

JNIEnv *vui_java(void) {
  JNIEnv *e;
  return (*java)->GetEnv(java, (void **)&e, JNI_VERSION_1_6) == JNI_OK ? e : NULL;
}

// On any thread: it needs no Java there.
static void wake(void *context) {
  (void)context;
  uint64_t one = 1;
  while (write(bell, &one, sizeof one) < 0 && errno == EINTR) {}
}
void vui_java_wake(void) { wake(NULL); }
static int rung(int fd, int events, void *data) {
  (void)events; (void)data;
  uint64_t times;
  if (over) return 0; // listens no longer
  if (read(fd, &times, sizeof times) < 0) return 1; // (somebody was there before: nothing to do)
  JNIEnv *e = vui_java();
  (*e)->CallStaticVoidMethod(e, native_class, woken, packed(vui_host_turn()));
  return 1; // goes on listening. What Java threw is thrown on by the looper
}

static void host_variant(JNIEnv *e, jclass c, jstring name) {
  (void)c;
  char *n = vui_utf8_of(e, name);
  vui_host_variant(n);
  free(n);
}
static void host_allows(JNIEnv *e, jclass c, jstring names) {
  (void)c;
  char *n = vui_utf8_of(e, names);
  vui_host_allows(n);
  free(n);
}
// packages/files' word, a weak one: an app without that package has none, and links and runs.
__attribute__((weak)) void vfiles_packed_in(const char *path);
static void host_packed(JNIEnv *e, jclass c, jstring path) {
  (void)c;
  char *p = vui_utf8_of(e, path);
  if (vfiles_packed_in) vfiles_packed_in(p);
  free(p);
}
static jlong host_begin(JNIEnv *e, jclass c) {
  (void)c;
  char trace[PROP_VALUE_MAX];
  traced = __system_property_get("debug.velvet.trace", trace) > 0 && trace[0] == '1';
  vui_system_begin(e);
  bell = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
  if (bell < 0) __android_log_assert("eventfd", "velvet", "no eventfd: %d", errno);
  ALooper_addFd(ALooper_forThread(), bell, ALOOPER_POLL_CALLBACK, ALOOPER_EVENT_INPUT, rung, NULL);
  return packed(vui_host_begin(wake, NULL));
}
static jlong host_turn(JNIEnv *e, jclass c) {
  (void)e; (void)c;
  return packed(vui_host_turn());
}
// A window is held from before the app hears of it until after it has let go.
static jlong host_surface(JNIEnv *e, jclass c, jint window, jobject surface, jdouble w, jdouble h, jdouble scale, jdouble top,
                          jdouble right, jdouble bottom, jdouble left) {
  (void)c;
  ANativeWindow *now = surface ? ANativeWindow_fromSurface(e, surface) : NULL, *before = held;
  const double edges[4] = {top, right, bottom, left};
  held = now;
  vui_next n = vui_host_surface(window, now, w, h, scale, edges);
  if (before) ANativeWindow_release(before); // (the same one again is counted twice meanwhile)
  return packed(n);
}
static jlong host_picture(JNIEnv *e, jclass c, jint window, jdouble time, jdouble interval) {
  (void)e; (void)c;
  return packed(vui_host_picture(window, time, interval));
}
enum { NUMBERS = 6, SOME = 32 }; // Native.FINGER_NUMBERS
static jlong host_fingers(JNIEnv *e, jclass c, jint window, jdoubleArray all, jint count, jint mods) {
  (void)c;
  double few[SOME * NUMBERS], *in = few;
  vui_finger some[SOME], *out = some;
  if (count > SOME) {
    in = malloc((size_t)count * NUMBERS * sizeof *in);
    out = malloc((size_t)count * sizeof *out);
    if (!in || !out) abort();
  }
  (*e)->GetDoubleArrayRegion(e, all, 0, count * NUMBERS, in);
  for (int i = 0; i < count; i++) {
    const double *f = in + i * NUMBERS;
    out[i] = (vui_finger){(int64_t)f[0], (int32_t)f[1], f[2], f[3], f[4], f[5]};
  }
  vui_next n = vui_host_fingers(window, out, count, mods);
  // For a trial by a cable (`adb shell setprop debug.velvet.trace 1`, before the app starts): whether fingers arrive, and whether
  // the app wants a picture after them, as it does when something on the page changed. Never what is typed.
  if (traced && count > 0)
    __android_log_print(ANDROID_LOG_INFO, "velvet", "trace: %d fingers, the first %d at %.0f %.0f: wants %d", (int)count,
                        (int)out[0].what, out[0].x, out[0].y, (int)n.wants);
  if (in != few) {
    free(in);
    free(out);
  }
  return packed(n);
}
static jlong host_key(JNIEnv *e, jclass c, jint window, jint key, jint action, jint mods, jint code, jstring text) {
  (void)c;
  char *t = text ? vui_utf8_of(e, text) : NULL;
  vui_next n = vui_host_key(window, key, action, mods, code, t);
  free(t);
  return packed(n);
}
static jlong host_text(JNIEnv *e, jclass c, jint window, jint what, jstring text, jint selected_from, jint selected_to,
                       jint clause_from, jint clause_to, jint replace_from, jint replace_to) {
  (void)c;
  char *t = vui_utf8_of(e, text);
  vui_places at = {.from = selected_from, .to = selected_to, .replace_from = replace_from, .replace_to = replace_to,
                   .clause_from = clause_from, .clause_to = clause_to};
  vui_next n = vui_host_text(window, what, t, &at);
  free(t);
  return packed(n);
}
static jlong host_edit(JNIEnv *e, jclass c, jint window, jint edit) {
  (void)e; (void)c;
  return packed(vui_host_edit(window, edit));
}
static jlong host_delete(JNIEnv *e, jclass c, jint window, jint before, jint after, jint points) {
  (void)e; (void)c;
  return packed(vui_host_delete(window, before, after, points));
}
// A text of ours for Java: UTF-8 that is right, as native/common gives it.
jstring vui_java_text(JNIEnv *e, const char *text) {
  size_t n = strlen(text), count = 0;
  jchar *units = malloc((n + 1) * sizeof *units);
  if (!units) abort();
  for (const uint8_t *s = (const uint8_t *)text; *s;) {
    int more = *s < 0x80 ? 0 : *s < 0xE0 ? 1 : *s < 0xF0 ? 2 : 3;
    uint32_t c = more ? *s & (0x3Fu >> more) : *s;
    for (s++; more > 0 && (*s & 0xC0) == 0x80; more--) c = c << 6 | (*s++ & 0x3F);
    if (c > 0xFFFF) units[count++] = (jchar)(0xD800 + ((c - 0x10000) >> 10));
    units[count++] = (jchar)(c > 0xFFFF ? 0xDC00 + (c & 0x3FF) : c);
  }
  jstring made = (*e)->NewString(e, units, (jsize)count);
  free(units);
  return made;
}
enum { FIELD_NUMBERS = 5 }; // Native.FIELD_NUMBERS
static jstring host_field(JNIEnv *e, jclass c, jint window, jintArray numbers) {
  (void)c;
  const vui_host_field *f = vui_host_field_now(window);
  if (!f) return NULL;
  const jint all[FIELD_NUMBERS] = {(jint)f->start, (jint)f->from, (jint)f->to, f->kind, f->flags};
  (*e)->SetIntArrayRegion(e, numbers, 0, FIELD_NUMBERS, all);
  return vui_java_text(e, f->text);
}
static jlong host_heard(JNIEnv *e, jclass c, jint window, jboolean on) {
  (void)e; (void)c;
  return packed(vui_host_heard(window, on));
}
static jlong host_ask(JNIEnv *e, jclass c, jint window, jlong id, jint ask, jint which, jdouble x, jdouble y, jstring text) {
  (void)c;
  char *t = text ? vui_utf8_of(e, text) : NULL;
  vui_next n = vui_host_ask(window, id, ask, which, x, y, t);
  free(t);
  return packed(n);
}
static jlong host_keyboard(JNIEnv *e, jclass c, jint window, jdouble height, jdouble seconds) {
  (void)e; (void)c;
  return packed(vui_host_keyboard(window, height, seconds));
}
static jlong host_front(JNIEnv *e, jclass c, jint window, jint how) {
  (void)e; (void)c;
  return packed(vui_host_front(window, how));
}
static jlong host_back(JNIEnv *e, jclass c, jint window, jint what, jdouble how_far, jint edge) {
  (void)e; (void)c;
  return packed(vui_host_back(window, what, how_far, edge));
}
static jlong host_link(JNIEnv *e, jclass c, jint window, jstring url) {
  (void)c;
  char *u = vui_utf8_of(e, url);
  vui_next n = vui_host_link(window, u);
  free(u);
  return packed(n);
}
static jlong host_memory(JNIEnv *e, jclass c) {
  (void)e; (void)c;
  return packed(vui_host_memory());
}
static jlong host_wishes(JNIEnv *e, jclass c) {
  (void)e; (void)c;
  return packed(vui_host_wishes());
}

// By a table and not by their names: so a wrong one is found as the library is loaded, and no name has to be seen from outside.
static const JNINativeMethod calls[] = {
    {"variant", "(Ljava/lang/String;)V", (void *)host_variant},
    {"allows", "(Ljava/lang/String;)V", (void *)host_allows},
    {"packed", "(Ljava/lang/String;)V", (void *)host_packed},
    {"begin", "()J", (void *)host_begin},
    {"turn", "()J", (void *)host_turn},
    {"surface", "(ILandroid/view/Surface;DDDDDDD)J", (void *)host_surface},
    {"picture", "(IDD)J", (void *)host_picture},
    {"fingers", "(I[DII)J", (void *)host_fingers},
    {"key", "(IIIIILjava/lang/String;)J", (void *)host_key},
    {"text", "(IILjava/lang/String;IIIIII)J", (void *)host_text},
    {"edit", "(II)J", (void *)host_edit},
    {"delete", "(IIII)J", (void *)host_delete},
    {"field", "(I[I)Ljava/lang/String;", (void *)host_field},
    {"heard", "(IZ)J", (void *)host_heard},
    {"ask", "(IJIIDDLjava/lang/String;)J", (void *)host_ask},
    {"keyboard", "(IDD)J", (void *)host_keyboard},
    {"front", "(II)J", (void *)host_front},
    {"back", "(IIDI)J", (void *)host_back},
    {"link", "(ILjava/lang/String;)J", (void *)host_link},
    {"memory", "()J", (void *)host_memory},
    {"wishes", "()J", (void *)host_wishes},
};

JNIEXPORT jint JNI_OnLoad(JavaVM *vm, void *reserved) {
  (void)reserved;
  JNIEnv *e;
  java = vm;
  if ((*vm)->GetEnv(vm, (void **)&e, JNI_VERSION_1_6) != JNI_OK) return JNI_ERR;
  jclass c = (*e)->FindClass(e, "velvet/host/Native");
  if (!c) return JNI_ERR; // Java says which
  native_class = (*e)->NewGlobalRef(e, c);
  woken = (*e)->GetStaticMethodID(e, native_class, "woken", "(J)V");
  if (!woken || (*e)->RegisterNatives(e, native_class, calls, sizeof calls / sizeof *calls) != JNI_OK) return JNI_ERR;
  if (!vui_system_load(e) || !vui_heard_load(e, native_class) || !vui_sound_load(e, native_class)) return JNI_ERR;
  return JNI_VERSION_1_6;
}
