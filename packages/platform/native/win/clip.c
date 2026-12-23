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
  if (put()) return;
  if (n % TRIES + 1 < TRIES) {
    vui_after(PAUSE / 1000.0, NULL, again, n + 1);
  } else {
    // Given up: what is on the clipboard is another's, and stays so.
    free(wanted);
    wanted = NULL;
  }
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

// As UTF-8, from malloc; NULL: longer than a paste may be, which is looked at before anything is made of it.
static char *pasted(const wchar_t *s, size_t room) {
  size_t units = wcsnlen(s, room < VUI_PASTE_MOST + 1 ? room : VUI_PASTE_MOST + 1); // none makes less than a byte
  if (WideCharToMultiByte(CP_UTF8, 0, s, (int)units, NULL, 0, NULL, NULL) > VUI_PASTE_MOST) return NULL;
  return vui_narrow(s, (int)units);
}
static int asking; // a thread is
static DWORD WINAPI ask_thread(void *context) {
  (void)context;
  char *text = NULL;
  DWORD change = GetClipboardSequenceNumber();
  for (int i = 0; i < TRIES; i++) {
    if (!OpenClipboard(NULL)) {
      Sleep(PAUSE);
      continue;
    }
    HGLOBAL g = GetClipboardData(CF_UNICODETEXT);
    const wchar_t *s = g ? GlobalLock(g) : NULL;
    if (s) {
      text = pasted(s, GlobalSize(g) / sizeof *s);
      GlobalUnlock(g);
    }
    change = GetClipboardSequenceNumber(); // after the owner gave it, which counts as a change
    CloseClipboard();
    break;
  }
  PostMessageW(vui_hub, VUI_CLIP, change, (LPARAM)text);
  return 0;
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
void vui_clip_told(char *text, DWORD change) {
  asking = 0;
  // Something else was copied since, maybe before the asking that is still open: that one wants the new.
  if (wanted || change != GetClipboardSequenceNumber()) vui_clip_ask(NULL);
  else vui_told_clipboard(&vui_win, text);
  free(text);
}

int64_t vui_test_clipboard_changes(void) { return GetClipboardSequenceNumber(); }
