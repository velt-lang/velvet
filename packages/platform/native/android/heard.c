// velvet/platform (internal), Android: what Heard.java asks for TalkBack, from host.h's words for a screen reader. Java gets a node in one
// call: its texts, and its numbers in two arrays. Which of Android's classes a role is said as stands here, beside the roles.
#include <jni.h>
#include <stdlib.h>
#include <string.h>

#include "../common/heard.h"
#include "../host.h"
#include "java.h"

// What TalkBack calls a thing is the name of the class it would be in Android's own toolkit. NULL: nothing special, a view.
static const char *class_of(int32_t role) {
  switch (role) {
    case HEARD_ROLE_button: case HEARD_ROLE_link: case HEARD_ROLE_menuitem: case HEARD_ROLE_tab: return "android.widget.Button";
    case HEARD_ROLE_checkbox: case HEARD_ROLE_menuitemcheckbox: return "android.widget.CheckBox";
    case HEARD_ROLE_radio: case HEARD_ROLE_menuitemradio: return "android.widget.RadioButton";
    case HEARD_ROLE_switch: return "android.widget.Switch";
    case HEARD_ROLE_textbox: case HEARD_ROLE_searchbox: case HEARD_ROLE_spinbutton: return "android.widget.EditText";
    case HEARD_ROLE_combobox: return "android.widget.Spinner";
    case HEARD_ROLE_slider: case HEARD_ROLE_scrollbar: return "android.widget.SeekBar";
    case HEARD_ROLE_progressbar: case HEARD_ROLE_meter: return "android.widget.ProgressBar";
    case HEARD_ROLE_img: return "android.widget.ImageView";
    case HEARD_ROLE_text: case HEARD_ROLE_heading: case HEARD_ROLE_paragraph: return "android.widget.TextView";
    case HEARD_ROLE_list: case HEARD_ROLE_listbox: case HEARD_ROLE_tree: return "android.widget.ListView";
    case HEARD_ROLE_grid: case HEARD_ROLE_table: case HEARD_ROLE_treegrid: return "android.widget.GridView";
    default: return NULL;
  }
}

enum { NUMBERS = 14, PLACES = 8, TEXTS = 7 }; // Heard.NUMBERS, PLACES, TEXTS
// NULL: there is no such node. `numbers`: id, parent, role, states, can, more, children, actions, from, to, level, index, count, and
// whether it is a heading; `places`: its box, then its number, least, most and step. The texts: name, description, value,
// placeholder, how the value is said, the states' own words, the class.
static jobjectArray heard_node_of(JNIEnv *e, jclass c, jint window, jlong id, jlongArray numbers, jdoubleArray places) {
  (void)c;
  const vui_host_node *n = vui_host_heard_node(window, id);
  if (!n) return NULL;
  const jlong all[NUMBERS] = {n->id, n->parent, n->role, n->states, n->can, n->more, n->children, n->actions, n->from, n->to,
                              n->level, n->index, n->count, n->role == HEARD_ROLE_heading};
  const jdouble where[PLACES] = {n->x, n->y, n->width, n->height, n->now, n->least, n->most, n->step};
  (*e)->SetLongArrayRegion(e, numbers, 0, NUMBERS, all);
  (*e)->SetDoubleArrayRegion(e, places, 0, PLACES, where);
  const char *class = class_of(n->role);
  const char *const texts[TEXTS] = {n->name, n->description, n->value, n->placeholder, n->said, n->states_said, class ? class : ""};
  jclass string = (*e)->FindClass(e, "java/lang/String");
  jobjectArray out = (*e)->NewObjectArray(e, TEXTS, string, NULL);
  for (int i = 0; out && i < TEXTS; i++) {
    jstring text = vui_java_text(e, texts[i]);
    (*e)->SetObjectArrayElement(e, out, i, text);
    (*e)->DeleteLocalRef(e, text);
  }
  return out;
}
static jlong heard_child(JNIEnv *e, jclass c, jint window, jlong id, jint which) {
  (void)e; (void)c;
  return vui_host_heard_child(window, id, which);
}
static jstring heard_action(JNIEnv *e, jclass c, jint window, jlong id, jint which) {
  (void)c;
  const char *name = vui_host_heard_action(window, id, which);
  return name ? vui_java_text(e, name) : NULL;
}
static jlong heard_at(JNIEnv *e, jclass c, jint window, jdouble x, jdouble y) {
  (void)e; (void)c;
  return vui_host_heard_at(window, x, y);
}
static jlong heard_focus(JNIEnv *e, jclass c, jint window) {
  (void)e; (void)c;
  return vui_host_heard_focus(window);
}
// Gives the kinds, and how many nodes changed (-1: read all anew) in the first place of `ids`' own count: Java's array is as long as it asks for.
static jint heard_changed(JNIEnv *e, jclass c, jint window, jlongArray ids, jintArray many) {
  (void)c;
  jsize most = (*e)->GetArrayLength(e, ids);
  int64_t *some = malloc(sizeof *some * (size_t)(most ? most : 1));
  int32_t kinds = 0;
  if (!some) abort();
  jint count = vui_host_heard_changed(window, some, most, &kinds);
  if (count > 0) (*e)->SetLongArrayRegion(e, ids, 0, count, (const jlong *)some);
  (*e)->SetIntArrayRegion(e, many, 0, 1, &count);
  free(some);
  return kinds;
}
static jstring heard_said(JNIEnv *e, jclass c, jint window, jintArray urgent) {
  (void)c;
  int32_t now = 0;
  const char *text = vui_host_heard_said(window, &now);
  if (!text) return NULL;
  (*e)->SetIntArrayRegion(e, urgent, 0, 1, &now);
  return vui_java_text(e, text);
}

static const JNINativeMethod calls[] = {
    {"heardNode", "(IJ[J[D)[Ljava/lang/String;", (void *)heard_node_of},
    {"heardChild", "(IJI)J", (void *)heard_child},
    {"heardAction", "(IJI)Ljava/lang/String;", (void *)heard_action},
    {"heardAt", "(IDD)J", (void *)heard_at},
    {"heardFocus", "(I)J", (void *)heard_focus},
    {"heardChanged", "(I[J[I)I", (void *)heard_changed},
    {"heardSaid", "(I[I)Ljava/lang/String;", (void *)heard_said},
};
int vui_heard_load(JNIEnv *e, jclass native) {
  return (*e)->RegisterNatives(e, native, calls, sizeof calls / sizeof *calls) == JNI_OK;
}
