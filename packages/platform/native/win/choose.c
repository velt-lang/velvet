// The system's dialog in which the user chooses files or a folder: an IFileOpenDialog. Each has a thread of its own: its `Show`
// returns when the user is done, two on one thread would end only in turns, and a folder on a computer that doesn't answer
// holds the thread that asks for it.
#include "win.h"

#include <shobjidl.h>
#include <stdlib.h>

static const GUID IS_UNKNOWN = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};
static const GUID IS_WINDOW = {0x114, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};
static const GUID IS_ITEM = {0x43826d1e, 0xe718, 0x42ee, {0xbc, 0x55, 0xa1, 0xe2, 0x61, 0xc3, 0x7b, 0xfe}};
static const GUID IS_EVENTS = {0x973510db, 0x7d7f, 0x452b, {0x89, 0x75, 0x74, 0xa8, 0x58, 0x28, 0xd3, 0x54}};
static const GUID IS_DIALOG = {0xd57c7288, 0xd4ad, 0x4768, {0xbe, 0x02, 0x9d, 0x96, 0x95, 0x32, 0xd9, 0x60}};
static const GUID DIALOG = {0xdc1c5a9c, 0xe88a, 0x4dde, {0xa5, 0xa1, 0x60, 0xf8, 0x2a, 0x20, 0xae, 0xf7}};

// One that is open. The first thread makes it and frees it, once the dialog's thread has told how it ended.
struct vui_choice {
  IFileDialogEvents com; // first: what COM is given is this
  vui_window *w;         // the first thread's alone; NULL: it has closed, and nobody is told
  HWND owner;
  HDESK desktop;
  int32_t flags;
  wchar_t *title, *from;
  // Both threads': each writes its own and then reads the other's, so that one of them closes the dialog.
  int gone;    // the window has closed
  HWND dialog; // NULL: it isn't there yet, or no more
  // How it ended.
  int32_t chosen;
  char **paths;
  int64_t count;
};

// --- The dialog's thread

static HRESULT STDMETHODCALLTYPE ask(IFileDialogEvents *e, REFIID id, void **out) {
  *out = IsEqualGUID(id, &IS_UNKNOWN) || IsEqualGUID(id, &IS_EVENTS) ? e : NULL;
  return *out ? S_OK : E_NOINTERFACE;
}
// It lives until the dialog's end has been told, when COM has let go of it.
static ULONG STDMETHODCALLTYPE held(IFileDialogEvents *e) {
  (void)e;
  return 1;
}
static HRESULT STDMETHODCALLTYPE nothing(IFileDialogEvents *e, IFileDialog *d) {
  (void)e, (void)d;
  return S_OK;
}
static HRESULT STDMETHODCALLTYPE changing(IFileDialogEvents *e, IFileDialog *d, IShellItem *to) {
  (void)e, (void)d, (void)to;
  return S_OK;
}
static HRESULT STDMETHODCALLTYPE violation(IFileDialogEvents *e, IFileDialog *d, IShellItem *i, FDE_SHAREVIOLATION_RESPONSE *r) {
  (void)e, (void)d, (void)i, (void)r;
  return E_NOTIMPL;
}
static HRESULT STDMETHODCALLTYPE overwrite(IFileDialogEvents *e, IFileDialog *d, IShellItem *i, FDE_OVERWRITE_RESPONSE *r) {
  (void)e, (void)d, (void)i, (void)r;
  return E_NOTIMPL;
}
// A folder is shown, first of all the one it begins with: the dialog has its window now.
static HRESULT STDMETHODCALLTYPE changed(IFileDialogEvents *e, IFileDialog *d) {
  vui_choice *c = (vui_choice *)e;
  IOleWindow *o;
  HWND hwnd = NULL;
  if (SUCCEEDED(d->lpVtbl->QueryInterface(d, &IS_WINDOW, (void **)&o))) {
    o->lpVtbl->GetWindow(o, &hwnd);
    o->lpVtbl->Release(o);
  }
  __atomic_store_n(&c->dialog, hwnd, __ATOMIC_SEQ_CST);
  if (__atomic_load_n(&c->gone, __ATOMIC_SEQ_CST)) PostMessageW(hwnd, WM_CLOSE, 0, 0);
  return S_OK;
}

// In UTF-8, from malloc. NULL: that can't say it (Windows takes half a character in a name), or it is no file.
static char *path_of(IShellItem *item) {
  wchar_t *path = NULL;
  if (FAILED(item->lpVtbl->GetDisplayName(item, SIGDN_FILESYSPATH, &path))) return NULL;
  int n = (int)wcslen(path);
  int whole = n && WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, path, n, NULL, 0, NULL, NULL);
  char *utf8 = whole ? vui_narrow(path, n) : NULL;
  CoTaskMemFree(path);
  return utf8;
}
static void take(vui_choice *c, IFileOpenDialog *d) {
  IShellItemArray *all;
  DWORD n = 0;
  c->chosen = VUI_CHOSEN_CANNOT;
  if (FAILED(d->lpVtbl->GetResults(d, &all))) return;
  if (SUCCEEDED(all->lpVtbl->GetCount(all, &n)) && (c->paths = calloc((size_t)n + 1, sizeof *c->paths))) {
    c->chosen = VUI_CHOSEN_PATHS;
    c->count = n;
    for (DWORD i = 0; i < n; i++) {
      IShellItem *item;
      if (FAILED(all->lpVtbl->GetItemAt(all, i, &item))) continue;
      c->paths[i] = path_of(item);
      item->lpVtbl->Release(item);
    }
  }
  all->lpVtbl->Release(all);
}
static void prepare(vui_choice *c, IFileOpenDialog *d) {
  FILEOPENDIALOGOPTIONS how = 0;
  d->lpVtbl->GetOptions(d, &how);
  // NOCHANGEDIR: else the program's own folder becomes the one the user looked at.
  how |= FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST | FOS_NOCHANGEDIR;
  how |= c->flags & VUI_CHOOSE_FOLDER ? FOS_PICKFOLDERS : FOS_FILEMUSTEXIST;
  if (c->flags & VUI_CHOOSE_MANY) how |= FOS_ALLOWMULTISELECT;
  d->lpVtbl->SetOptions(d, how);
  if (*c->title) d->lpVtbl->SetTitle(d, c->title);
  IShellItem *from;
  if (*c->from && SUCCEEDED(SHCreateItemFromParsingName(c->from, NULL, &IS_ITEM, (void **)&from))) {
    d->lpVtbl->SetFolder(d, from);
    from->lpVtbl->Release(from);
  }
}
static void show(vui_choice *c) {
  IFileOpenDialog *d;
  DWORD events = 0;
  if (FAILED(CoCreateInstance(&DIALOG, NULL, CLSCTX_INPROC_SERVER, &IS_DIALOG, (void **)&d))) return;
  prepare(c, d);
  // Without them nothing could close it when its window goes.
  if (SUCCEEDED(d->lpVtbl->Advise(d, &c->com, &events))) {
    HRESULT ended = d->lpVtbl->Show(d, c->owner);
    __atomic_store_n(&c->dialog, NULL, __ATOMIC_SEQ_CST);
    if (ended == S_OK) take(c, d);
    else if (ended == HRESULT_FROM_WIN32(ERROR_CANCELLED)) c->chosen = VUI_CHOSEN_NONE;
    d->lpVtbl->Unadvise(d, events);
  }
  d->lpVtbl->Release(d);
}
static DWORD WINAPI choose_thread(void *context) {
  vui_choice *c = context;
  SetThreadDesktop(c->desktop); // its window's: a thread begins on the program's
  if (SUCCEEDED(CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE))) {
    show(c);
    CoUninitialize();
  }
  SendMessageW(vui_hub, VUI_CHOICE, 0, (LPARAM)c); // sent, not posted: a full queue would lose it
  return 0;
}

// --- The first thread

static void forget(vui_choice *c) {
  for (int64_t i = 0; i < c->count; i++) free(c->paths[i]);
  free(c->paths);
  free(c->title);
  free(c->from);
  free(c);
}
int vui_choose(vui_window *w, int32_t flags, const char *title, const char *from) {
  static IFileDialogEventsVtbl does = {ask,     held,    held,      nothing, changing,
                                       changed, nothing, violation, nothing, overwrite};
  win_window *o = vui_win_of(w);
  vui_choice *c = calloc(1, sizeof *c);
  if (!c) return 0;
  c->com.lpVtbl = &does;
  c->w = w;
  c->owner = o->hwnd;
  c->desktop = GetThreadDesktop(GetCurrentThreadId());
  c->flags = flags;
  c->chosen = VUI_CHOSEN_CANNOT;
  c->title = vui_wide(title);
  c->from = vui_wide(from);
  for (wchar_t *s = c->from; *s; s++) if (*s == '/') *s = '\\'; // the shell knows no other
  HANDLE t = CreateThread(NULL, 0, choose_thread, c, 0, NULL);
  if (!t) {
    forget(c);
    return 0;
  }
  CloseHandle(t);
  o->choice = c;
  return 1;
}
// What the dialog itself asks or says just now (there is no such file), or the dialog. GetLastActivePopup and GW_ENABLEDPOPUP
// know nothing of one that was never active.
static BOOL CALLBACK asks(HWND hwnd, LPARAM found) {
  wchar_t class[8];
  int is_dialog = GetClassNameW(hwnd, class, 8) && !wcscmp(class, L"#32770");
  if (is_dialog && IsWindowEnabled(hwnd)) *(HWND *)found = hwnd;
  return !is_dialog || !IsWindowEnabled(hwnd);
}
static HWND in_front(HWND dialog) {
  HWND found = dialog;
  if (!IsWindowEnabled(dialog)) EnumThreadWindows(GetWindowThreadProcessId(dialog, NULL), asks, (LPARAM)&found);
  return found;
}
void vui_choose_front(vui_window *w) {
  vui_choice *c = vui_win_of(w)->choice;
  HWND dialog = c ? __atomic_load_n(&c->dialog, __ATOMIC_SEQ_CST) : NULL;
  if (dialog) SetForegroundWindow(in_front(dialog));
}
void vui_choose_closed(win_window *o) {
  vui_choice *c = o->choice;
  if (!c) return;
  o->choice = NULL;
  c->w = NULL;
  __atomic_store_n(&c->gone, 1, __ATOMIC_SEQ_CST);
  HWND dialog = __atomic_load_n(&c->dialog, __ATOMIC_SEQ_CST);
  if (!dialog) return;
  // First what it may ask itself: it hears nothing before that is answered.
  HWND first = in_front(dialog);
  if (first != dialog) PostMessageW(first, WM_CLOSE, 0, 0);
  PostMessageW(dialog, WM_CLOSE, 0, 0);
}
void vui_choose_ended(vui_choice *c) {
  if (c->w) {
    vui_win_of(c->w)->choice = NULL;
    vui_told_chosen(c->w, c->chosen, (const char *const *)c->paths, c->count);
  }
  forget(c);
}
