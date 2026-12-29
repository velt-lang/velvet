// platform (internal): the system's dialog for files, of native/win/choose.c, with its answers. They are real ones, but on a
// desktop of this program's own, which is never the one on the screen. win.test.velt builds and runs it.
#include <stdio.h>
#include <string.h>

// The dialog's thread, to wait for its end.
#include "../../native/win/win.h"
static HANDLE thread;
static BOOL keep(HANDLE t) {
  if (thread) CloseHandle(thread);
  thread = t;
  return TRUE;
}
#define CloseHandle keep
#include "../../native/win/choose.c"
#undef CloseHandle

enum { NAME = 0x47C }; // the field for a file's name (cmb13)

static int wrong;
#define HOLDS(what) ((what) ? (void)0 : (void)(wrong = 1, printf("line %d: not %s\n", __LINE__, #what)))

static HWND of(vui_window *w) { return vui_win_of(w)->hwnd; }

// The messages, until `*done` or something is wrong with the program: a minute.
static int until(int (*done)(void *), void *of_what) {
  ULONGLONG end = GetTickCount64() + 60000;
  while (!done(of_what)) {
    if (GetTickCount64() > end) return 0;
    MsgWaitForMultipleObjectsEx(0, NULL, 10, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
    for (MSG m; PeekMessageW(&m, NULL, 0, 0, PM_REMOVE);) DispatchMessageW(&m);
  }
  return 1;
}

// What was told.
static int32_t told[8];
static char paths[8][1024];
static vui_window *whose[8];
static int answers;
static void hear(void) {
  for (vui_event e; (e = vui_next_event()).kind;) {
    if (e.kind != VUI_CHOSEN || answers == 8) continue;
    told[answers] = e.a;
    whose[answers] = e.window;
    snprintf(paths[answers++], sizeof *paths, "%s", e.text ? e.text : "");
  }
}
static int answered(void *n) {
  hear();
  return answers >= *(int *)n;
}
static int ended(void *t) {
  hear();
  return WaitForSingleObject(t, 0) == WAIT_OBJECT_0;
}
static int wait_answers(int n) { return until(answered, &n); }

// The dialogs of this desktop.
typedef struct { HWND owner, found; } search;
static BOOL CALLBACK look(HWND hwnd, LPARAM lp) {
  search *s = (search *)lp;
  wchar_t class[32];
  GetClassNameW(hwnd, class, 32);
  if (!wcscmp(class, L"#32770") && GetWindow(hwnd, GW_OWNER) == s->owner) s->found = hwnd;
  return !s->found;
}
static HWND dialog_of(HWND owner) {
  search s = {owner, NULL};
  EnumDesktopWindows(GetThreadDesktop(GetCurrentThreadId()), look, (LPARAM)&s);
  return s.found;
}
static int is_open(void *w) { return vui_win_of(w)->choice && __atomic_load_n(&vui_win_of(w)->choice->dialog, __ATOMIC_SEQ_CST); }
static HWND opened(vui_window *w) {
  HOLDS(until(is_open, w));
  HWND d = dialog_of(of(w));
  HOLDS(d && vui_win_of(w)->choice->dialog == d);
  return d;
}

static BOOL CALLBACK field(HWND hwnd, LPARAM lp) {
  wchar_t class[32];
  GetClassNameW(hwnd, class, 32);
  if (wcscmp(class, L"Edit") || GetDlgCtrlID(GetParent(hwnd)) != NAME) return TRUE;
  *(HWND *)lp = hwnd;
  return FALSE;
}
static int has_field(void *d) {
  HWND name = NULL;
  EnumChildWindows(d, field, (LPARAM)&name);
  return name != NULL;
}
static void type(HWND d, const wchar_t *text) {
  HWND name = NULL;
  HOLDS(until(has_field, d));
  EnumChildWindows(d, field, (LPARAM)&name);
  SendMessageW(name, WM_SETTEXT, 0, (LPARAM)text);
}
static void ok(HWND d) { PostMessageW(d, WM_COMMAND, IDOK, 0); }

static vui_window *window(void) { return vui_window_open("choose", 40, 50, 300, 200, 0, 0); }

static void nothing_chosen(void) {
  vui_window *w = window();
  answers = 0;
  HOLDS(vui_window_choose(w, VUI_CHOOSE_FOLDER, "Velg \xC3\xA5", ""));
  HWND d = opened(w);
  wchar_t title[32];
  GetWindowTextW(d, title, 32);
  HOLDS(!wcscmp(title, L"Velg \xE5"));
  HOLDS(!IsWindowEnabled(of(w)) && w->covered);
  HOLDS(!vui_window_choose(w, 0, "", "") && !dialog_of(d)); // one is there
  PostMessageW(d, WM_CLOSE, 0, 0);
  HOLDS(wait_answers(1) && told[0] == VUI_CHOSEN_NONE && whose[0] == w);
  HOLDS(until(ended, thread) && answers == 1);
  HOLDS(IsWindowEnabled(of(w)) && !w->covered && !dialog_of(of(w)) && !vui_win_of(w)->choice);
  // It can be asked again.
  HOLDS(vui_window_choose(w, 0, "", ""));
  PostMessageW(opened(w), WM_CLOSE, 0, 0);
  HOLDS(wait_answers(2) && told[1] == VUI_CHOSEN_NONE);
  vui_window_close(w);
}

static wchar_t folder[MAX_PATH];
static char narrow[MAX_PATH * 3]; // the same, with "/", as a program may give it
static void write(const wchar_t *name) {
  wchar_t path[MAX_PATH];
  swprintf(path, MAX_PATH, L"%ls\\%ls", folder, name);
  CloseHandle(CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL));
}
static void files_there(void) {
  wchar_t temp[MAX_PATH];
  GetTempPathW(MAX_PATH, temp);
  GetLongPathNameW(temp, temp, MAX_PATH);
  swprintf(folder, MAX_PATH, L"%lsvelvet-choose \xE5 %lu", temp, GetCurrentProcessId());
  CreateDirectoryW(folder, NULL);
  write(L"a.txt");
  write(L"\x6F22 2.txt");
  char *utf8 = vui_narrow(folder, (int)wcslen(folder));
  snprintf(narrow, sizeof narrow, "%s", utf8);
  free(utf8);
}
static void files_gone(void) {
  wchar_t path[MAX_PATH];
  swprintf(path, MAX_PATH, L"%ls\\a.txt", folder);
  DeleteFileW(path);
  swprintf(path, MAX_PATH, L"%ls\\\x6F22 2.txt", folder);
  DeleteFileW(path);
  HOLDS(RemoveDirectoryW(folder)); // nobody holds it
}

static void something_chosen(void) {
  vui_window *w = window();
  char from[sizeof narrow], all[2048];
  wchar_t before[MAX_PATH], after[MAX_PATH];
  GetCurrentDirectoryW(MAX_PATH, before);
  strcpy(from, narrow);
  for (char *s = from; *s; s++) if (*s == '\\') *s = '/';

  answers = 0;
  vui_window_choose(w, VUI_CHOOSE_FOLDER, "", from);
  ok(opened(w)); // the one it began with
  HOLDS(wait_answers(1) && told[0] == VUI_CHOSEN_PATHS);
  snprintf(all, sizeof all, "%s\n", narrow);
  HOLDS(!strcmp(paths[0], all));

  vui_window_choose(w, 0, "", from);
  HWND d = opened(w);
  type(d, L"a.txt");
  ok(d);
  HOLDS(wait_answers(2) && told[1] == VUI_CHOSEN_PATHS);
  snprintf(all, sizeof all, "%s\\a.txt\n", narrow);
  HOLDS(!strcmp(paths[1], all));

  vui_window_choose(w, VUI_CHOOSE_MANY, "", from);
  d = opened(w);
  type(d, L"\"a.txt\" \"\x6F22 2.txt\"");
  ok(d);
  HOLDS(wait_answers(3) && told[2] == VUI_CHOSEN_PATHS);
  snprintf(all, sizeof all, "%s\\a.txt\n%s\\\xE6\xBC\xA2 2.txt\n", narrow, narrow);
  HOLDS(!strcmp(paths[2], all));

  GetCurrentDirectoryW(MAX_PATH, after);
  HOLDS(!wcscmp(before, after));
  HOLDS(until(ended, thread));
  vui_window_close(w);
}

static int says(void *d) { return dialog_of(d) != NULL; }
static int comes(void *w) { return is_open(w) || dialog_of(of(w)); }
static void window_closes(void) {
  answers = 0;
  // Before the dialog is there.
  vui_window *w = window();
  vui_window_choose(w, 0, "", "");
  vui_window_close(w);
  HOLDS(until(ended, thread));
  // As it comes: it is there, and hasn't said so yet.
  int early = 0;
  for (int i = 0; i < 20 && !early; i++) {
    w = window();
    vui_window_choose(w, 0, "", "");
    until(comes, w);
    early = !is_open(w);
    vui_window_close(w);
    HOLDS(until(ended, thread));
  }
  HOLDS(early);
  // While it is.
  w = window();
  vui_window_choose(w, VUI_CHOOSE_FOLDER, "", "");
  HWND d = opened(w);
  vui_window_close(w);
  HOLDS(until(ended, thread) && !IsWindow(d));
  // While the dialog itself says that there is no such file.
  w = window();
  vui_window_choose(w, 0, "", narrow);
  d = opened(w);
  type(d, L"none.txt");
  ok(d);
  HOLDS(until(says, d));
  vui_window_close(w);
  HOLDS(until(ended, thread) && !IsWindow(d));
  hear();
  HOLDS(!answers);
}

// Each window has its own, and the one that ends first is answered first.
static void two_windows(void) {
  vui_window *a = window(), *b = window();
  answers = 0;
  vui_window_choose(a, 0, "", "");
  HWND first = opened(a);
  vui_window_choose(b, VUI_CHOOSE_FOLDER, "", "");
  HWND second = opened(b);
  PostMessageW(first, WM_CLOSE, 0, 0);
  HOLDS(wait_answers(1) && whose[0] == a && IsWindow(second));
  PostMessageW(second, WM_CLOSE, 0, 0);
  HOLDS(wait_answers(2) && whose[1] == b);
  HOLDS(until(ended, thread));
  vui_window_close(a);
  vui_window_close(b);
}

int main(void) {
  HDESK own = CreateDesktopW(L"velvet choose", NULL, NULL, 0, GENERIC_ALL, NULL);
  if (!own || !SetThreadDesktop(own)) return printf("no desktop: %lu\n", GetLastError()), 1;
  if (!vui_os_begin()) return printf("no loop\n"), 1;
  files_there();
  nothing_chosen();
  something_chosen();
  window_closes();
  two_windows();
  files_gone();
  return wrong;
}
