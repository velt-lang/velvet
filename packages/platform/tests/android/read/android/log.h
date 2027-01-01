// platform, tests: Android's log, as far as tests/android/picture.c names it: so that a compiler of another system can read that
// file, which no check builds (chosen.test.velt).
#ifndef VUI_TESTS_ANDROID_LOG_H
#define VUI_TESTS_ANDROID_LOG_H

enum { ANDROID_LOG_INFO = 4, ANDROID_LOG_WARN, ANDROID_LOG_ERROR };
int __android_log_print(int priority, const char *tag, const char *format, ...);
int __android_log_write(int priority, const char *tag, const char *text);

#endif
