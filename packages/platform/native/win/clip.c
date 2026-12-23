// The clipboard. Another program may hold it open for a moment, so it is tried again; and the one that copied may give
// its text only when it is asked, for as long as it likes, so a thread does the asking.
#include "win.h"

#include <stdlib.h>
#include <string.h>

enum { TRIES = 20, PAUSE = 50 }; // so often, so far apart (ms)

static wchar_t *wanted; // what is to go on it, while it can't be opened
static int32_t round_;  // of `wanted`: an earlier one is of no use

static int put(void) {
  if (!OpenClipboard(vui_hub)) return 0;
  size_t bytes = (wcslen(wanted) + 1) * sizeof *wanted;
  HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, bytes);
  if (g) {
    memcpy(GlobalLock(g), wanted, bytes);
    GlobalUnlock(g);
    EmptyClipboard();
    if (!SetClipboardData(CF_UNICODETEXT, g)) GlobalFree(g); // else it is Windows'
  }
  CloseClipboard();
  free(wanted);
  wanted = NULL;
  return 1;
}
static void again(vui_window *w, int32_t n) {
  (void)w;
  if (!wanted || n / TRIES != round_) return;
  if (!put() && n % TRIES + 1 < TRIES) vui_after(PAUSE / 1000.0, NULL, again, n + 1);
}
void vui_clip_set(const char *text) {
  // Lines end with \r\n there.
  size_t n = 1;
  for (const char *s = text; *s; s++) n += *s == '\n' ? 2 : 1;
  char *lines = malloc(n), *to = lines;
  for (const char *s = text; *s; s++) {
    if (*s == '\n' && (s == text || s[-1] != '\r')) *to++ = '\r';
    *to++ = *s;
  }
  *to = 0;
  free(wanted);
  wanted = vui_wide(lines);
  free(lines);
  round_ = (round_ + 1) % 100000;
  if (!put()) vui_after(PAUSE / 1000.0, NULL, again, round_ * TRIES);
}

static int asking; // a thread is
static DWORD WINAPI ask_thread(void *context) {
  (void)context;
  char *text = NULL;
  for (int i = 0; i < TRIES; i++) {
    if (!OpenClipboard(NULL)) {
      Sleep(PAUSE);
      continue;
    }
    HGLOBAL g = GetClipboardData(CF_UNICODETEXT);
    const wchar_t *s = g ? GlobalLock(g) : NULL;
    if (s) {
      text = vui_narrow(s, (int)wcsnlen(s, GlobalSize(g) / sizeof *s));
      GlobalUnlock(g);
    }
    CloseClipboard();
    break;
  }
  PostMessageW(vui_hub, VUI_CLIP, 0, (LPARAM)text);
  return 0;
}
void vui_clip_told(char *text) {
  asking = 0;
  vui_told_clipboard(&vui_win, text);
  free(text);
}
void vui_clip_ask(vui_window *w) {
  (void)w;
  if (wanted) { // ours, and not there yet
    char *text = vui_narrow(wanted, (int)wcslen(wanted));
    vui_told_clipboard(&vui_win, text);
    free(text);
    return;
  }
  if (asking) return;
  HANDLE t = CreateThread(NULL, 0, ask_thread, NULL, 0, NULL);
  asking = t != NULL;
  if (t) CloseHandle(t);
}

int64_t vui_test_clipboard_changes(void) { return GetClipboardSequenceNumber(); }
