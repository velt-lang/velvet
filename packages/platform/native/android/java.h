// velvet/platform (internal), Android: between host.c, which Java calls, and system.c, which calls Java.
#ifndef VUI_ANDROID_JAVA_H
#define VUI_ANDROID_JAVA_H

#include <jni.h>

// This thread's; NULL on one that Java doesn't know.
JNIEnv *vui_java(void);
// UTF-8 of a Java text, from malloc; a NULL is an empty one.
char *vui_utf8_of(JNIEnv *e, jstring s);
// A text of ours for Java; `text` is UTF-8 that is right.
jstring vui_java_text(JNIEnv *e, const char *text);
// heard.c, as the library is loaded: what Heard.java asks, on the class of Native.java. 0: a method isn't there.
int vui_heard_load(JNIEnv *e, jclass native);
// sound.c, the same: what Sound.java says and asks.
int vui_sound_load(JNIEnv *e, jclass native);
// host.c: the first thread makes a turn soon, and Java hears that it did (`woken`). On any thread; before the app began: nothing.
void vui_java_wake(void);
// system.c as the library is loaded, and before the app begins. 0: a method isn't there.
int vui_system_load(JNIEnv *e);
void vui_system_begin(JNIEnv *e);

#endif
