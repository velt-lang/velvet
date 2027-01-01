// velvet/platform (internal), Android: what the host says to the app's sound, and hears of it (packages/sound's sound.h, "for the
// system's side of an app"). The words are weak ones: an app without sound has none of them, and links and runs.
#include <stdint.h>

#include "java.h"

__attribute__((weak)) void vsnd_rest(int32_t why, int32_t on);
__attribute__((weak)) int32_t vsnd_wanted(void);
__attribute__((weak)) void vsnd_wanted_by(void (*tell)(void));

// On any thread: Sound.java looks at the first one's next turn.
static void told(void) { vui_java_wake(); }

static void sound_rest(JNIEnv *e, jclass c, jint why, jboolean on) {
  (void)e; (void)c;
  if (vsnd_rest) vsnd_rest(why, on);
}
static jboolean sound_wanted(JNIEnv *e, jclass c) {
  (void)e; (void)c;
  return vsnd_wanted && vsnd_wanted();
}

static const JNINativeMethod calls[] = {
    {"soundRest", "(IZ)V", (void *)sound_rest},
    {"soundWanted", "()Z", (void *)sound_wanted},
};
int vui_sound_load(JNIEnv *e, jclass native) {
  if (vsnd_wanted_by) vsnd_wanted_by(told);
  return (*e)->RegisterNatives(e, native, calls, sizeof calls / sizeof *calls) == JNI_OK;
}
