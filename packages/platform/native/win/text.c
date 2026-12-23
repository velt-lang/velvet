// Input methods, by IMM32, which every one of Windows' answers to. What is composed stands in our text, and only the
// choice of words is a window of the input method's.
#include "win.h"

#include <imm.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

static const vui_span NONE = {-1, -1};

// The words to choose from appear below the caret, and never over it.
static void place(vui_window *w, HIMC c) {
  LONG x = (LONG)lround(w->caret[0] * w->scale), y = (LONG)lround(w->caret[1] * w->scale);
  LONG right = (LONG)lround((w->caret[0] + w->caret[2]) * w->scale);
  LONG bottom = (LONG)lround((w->caret[1] + w->caret[3]) * w->scale);
  CANDIDATEFORM words = {.dwStyle = CFS_EXCLUDE, .ptCurrentPos = {x, bottom}, .rcArea = {x, y, right, bottom}};
  COMPOSITIONFORM text = {.dwStyle = CFS_POINT, .ptCurrentPos = {x, y}};
  ImmSetCandidateWindow(c, &words);
  ImmSetCompositionWindow(c, &text);
}

void vui_text(vui_window *w) {
  win_window *o = vui_win_of(w);
  int on = vui_ime_on(w);
  if (on && !o->composes) ImmAssociateContextEx(o->hwnd, NULL, IACE_DEFAULT);
  HIMC c = ImmGetContext(o->hwnd);
  if (c && on) place(w, c);
  if (c && !on && o->composes) ImmNotifyIME(c, NI_COMPOSITIONSTR, CPS_CANCEL, 0);
  if (c) ImmReleaseContext(o->hwnd, c);
  // Without a text input keys are keys: a game's W is no letter of a Japanese word.
  if (!on) {
    ImmAssociateContextEx(o->hwnd, NULL, 0);
    o->again = NONE;
  }
  o->composes = on;
}

// A part of what is composed, from malloc, and its length in bytes.
static void *part(HIMC c, DWORD which, int *bytes) {
  LONG n = ImmGetCompositionStringW(c, which, NULL, 0);
  *bytes = n > 0 ? (int)n : 0;
  char *s = calloc((size_t)*bytes + 2, 1);
  if (n > 0) ImmGetCompositionStringW(c, which, s, (DWORD)n);
  return s;
}
static void composed(vui_window *w, HIMC c, LPARAM what) {
  win_window *o = vui_win_of(w);
  vui_span again = o->again;
  o->again = NONE;
  int bytes;
  if (what & GCS_RESULTSTR) {
    wchar_t *s = part(c, GCS_RESULTSTR, &bytes);
    char *text = vui_narrow(s, bytes / 2);
    vui_told_insert(w, text, again);
    free(text);
    free(s);
    again = NONE;
  }
  if (!(what & GCS_COMPSTR)) {
    if (!what) vui_told_mark(w, "", NONE, NONE, NONE); // given up
    return;
  }
  wchar_t *s = part(c, GCS_COMPSTR, &bytes);
  int n = bytes / 2, looks;
  char *how = part(c, GCS_COMPATTR, &looks);
  vui_span clause = NONE;
  for (int i = 0; i < looks && i < n; i++) {
    if (how[i] != ATTR_TARGET_CONVERTED && how[i] != ATTR_TARGET_NOTCONVERTED) continue;
    if (clause.from < 0) clause.from = i;
    clause.to = i + 1;
  }
  LONG caret = what & GCS_CURSORPOS ? ImmGetCompositionStringW(c, GCS_CURSORPOS, NULL, 0) & 0xFFFF : n;
  char *text = vui_narrow(s, n);
  vui_told_mark(w, text, (vui_span){caret, caret}, clause, again);
  free(text);
  free(how);
  free(s);
}

// The program's text around the caret for the input method, with the selection in it: asked first for how large it is
// (`to` NULL), then for itself. 0: there is none.
static LRESULT around(vui_window *w, RECONVERTSTRING *to) {
  vui_span got, selected = vui_ime_selected(w);
  char *text = vui_ime_text(w, (vui_span){0, INT64_MAX}, &got);
  if (!text) return 0;
  wchar_t *s = vui_wide(text);
  free(text);
  size_t bytes = wcslen(s) * 2, all = sizeof *to + bytes + 2;
  if (to) {
    if (to->dwSize < all) {
      free(s);
      return 0;
    }
    *to = (RECONVERTSTRING){.dwSize = to->dwSize, .dwStrLen = (DWORD)(bytes / 2), .dwStrOffset = sizeof *to};
    to->dwCompStrLen = to->dwTargetStrLen = (DWORD)(selected.to - selected.from);
    to->dwCompStrOffset = to->dwTargetStrOffset = (DWORD)(selected.from - got.from) * 2;
    memcpy(to + 1, s, bytes + 2);
  }
  free(s);
  return (LRESULT)all;
}
static LRESULT asked(vui_window *w, WPARAM what, LPARAM lp, int *known) {
  *known = 1;
  switch (what) {
    case IMR_DOCUMENTFEED:
    case IMR_RECONVERTSTRING:
      return around(w, (RECONVERTSTRING *)lp);
    case IMR_CONFIRMRECONVERTSTRING: {
      // It chose the word at the caret: what it composes next takes that one's place.
      const RECONVERTSTRING *r = (const RECONVERTSTRING *)lp;
      vui_span got;
      free(vui_ime_text(w, (vui_span){0, INT64_MAX}, &got));
      int64_t from = got.from + r->dwCompStrOffset / 2;
      vui_win_of(w)->again = (vui_span){from, from + r->dwCompStrLen};
      return 1;
    }
    case IMR_QUERYCHARPOSITION: {
      IMECHARPOSITION *at = (IMECHARPOSITION *)lp;
      HWND hwnd = vui_win_of(w)->hwnd;
      at->pt = (POINT){(LONG)lround(w->caret[0] * w->scale), (LONG)lround(w->caret[1] * w->scale)};
      ClientToScreen(hwnd, &at->pt);
      at->cLineHeight = (UINT)lround(w->caret[3] * w->scale);
      GetClientRect(hwnd, &at->rcDocument);
      MapWindowPoints(hwnd, NULL, (POINT *)&at->rcDocument, 2);
      return 1;
    }
  }
  *known = 0;
  return 0;
}

// Gives 1 when the message was an input method's, with its `result`.
int vui_text_message(vui_window *w, UINT m, WPARAM wp, LPARAM lp, LRESULT *result) {
  if (!vui_ime_on(w)) return 0;
  HWND hwnd = vui_win_of(w)->hwnd;
  *result = 0;
  switch (m) {
    case WM_IME_SETCONTEXT: // the text is ours to show
      *result = DefWindowProcW(hwnd, m, wp, lp & ~(LPARAM)ISC_SHOWUICOMPOSITIONWINDOW);
      return 1;
    case WM_IME_STARTCOMPOSITION:
      vui_text(w);
      return 1;
    case WM_IME_COMPOSITION: {
      HIMC c = ImmGetContext(hwnd);
      if (!c) return 0;
      composed(w, c, lp);
      ImmReleaseContext(hwnd, c);
      return 1;
    }
    case WM_IME_ENDCOMPOSITION:
      if (vui_ime_composes(w)) vui_told_mark(w, "", NONE, NONE, NONE);
      return 1;
    case WM_IME_REQUEST: {
      int known;
      *result = asked(w, wp, lp, &known);
      return known;
    }
  }
  return 0;
}
