// Files that somebody drags over a window and lets go there, from the Explorer or any other program: OLE's drop target.
#define COBJMACROS
#define CINTERFACE
#include "win.h"

#include <ole2.h>
#include <shellapi.h>
#include <stdlib.h>

typedef struct {
  IDropTarget com; // first: OLE's pointer is ours
  LONG users;
  vui_window *w; // NULL: closed, or it takes no more files
  int files;     // what is dragged now has some
} target;

static FORMATETC of_files = {CF_HDROP, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};

static HRESULT STDMETHODCALLTYPE ask(IDropTarget *t, REFIID id, void **out) {
  static const GUID unknown = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}},
                    drop = {0x122, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};
  *out = IsEqualGUID(id, &unknown) || IsEqualGUID(id, &drop) ? t : NULL;
  if (!*out) return E_NOINTERFACE;
  IDropTarget_AddRef(t);
  return S_OK;
}
static ULONG STDMETHODCALLTYPE add(IDropTarget *t) { return (ULONG)InterlockedIncrement(&((target *)t)->users); }
static ULONG STDMETHODCALLTYPE release(IDropTarget *t) {
  LONG users = InterlockedDecrement(&((target *)t)->users);
  if (!users) free(t);
  return (ULONG)users;
}

// Tells of them, and answers with what will be done: a copy, and never what would let the other program delete them.
static HRESULT tell(target *t, int32_t what, POINTL at, const char *paths, DWORD *effect) {
  int takes = 0;
  if (t->w) {
    POINT p = {at.x, at.y};
    ScreenToClient(vui_win_of(t->w)->hwnd, &p);
    if (!t->files || !(*effect & DROPEFFECT_COPY)) what = VUI_DROP_LEAVE;
    takes = vui_told_drop(t->w, what, p.x / t->w->scale, p.y / t->w->scale, paths);
    vui_holes(t->w); // no mouse message comes while something is dragged
  }
  *effect = takes ? DROPEFFECT_COPY : DROPEFFECT_NONE;
  return S_OK;
}
static HRESULT STDMETHODCALLTYPE enter(IDropTarget *t, IDataObject *what, DWORD keys, POINTL at, DWORD *effect) {
  (void)keys;
  ((target *)t)->files = IDataObject_QueryGetData(what, &of_files) == S_OK;
  return tell((target *)t, VUI_DROP_OVER, at, NULL, effect);
}
static HRESULT STDMETHODCALLTYPE over(IDropTarget *t, DWORD keys, POINTL at, DWORD *effect) {
  (void)keys;
  return tell((target *)t, VUI_DROP_OVER, at, NULL, effect);
}
static HRESULT STDMETHODCALLTYPE leave(IDropTarget *t) {
  DWORD none = 0;
  return tell((target *)t, VUI_DROP_LEAVE, (POINTL){0, 0}, NULL, &none);
}

// Their paths, each ended by \n, which no name has on Windows; from malloc. Without those that UTF-8 can't say: Windows
// takes half a character in a name.
static char *paths_of(HDROP files) {
  UINT n = DragQueryFileW(files, 0xFFFFFFFF, NULL, 0);
  size_t room = 1, used = 0;
  for (UINT i = 0; i < n; i++) room += DragQueryFileW(files, i, NULL, 0) + 1;
  wchar_t *all = calloc(room, sizeof *all);
  for (UINT i = 0; i < n; i++) {
    UINT one = DragQueryFileW(files, i, all + used, (UINT)(room - used));
    if (!one || !WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, all + used, (int)one, NULL, 0, NULL, NULL)) continue;
    used += one;
    all[used++] = '\n';
  }
  char *paths = vui_narrow(all, (int)used);
  free(all);
  return paths;
}
static HRESULT STDMETHODCALLTYPE let_go(IDropTarget *t, IDataObject *what, DWORD keys, POINTL at, DWORD *effect) {
  (void)keys;
  STGMEDIUM m = {0};
  char *paths = NULL;
  if (((target *)t)->files && IDataObject_GetData(what, &of_files, &m) == S_OK) {
    paths = paths_of((HDROP)m.hGlobal);
    ReleaseStgMedium(&m);
  }
  HRESULT result = tell((target *)t, VUI_DROP_FILES, at, paths, effect);
  free(paths);
  return result;
}

void vui_no_files(win_window *o) {
  if (!o->target) return;
  RevokeDragDrop(o->hwnd);
  ((target *)o->target)->w = NULL; // another program may hold it a little longer
  release(o->target);
  o->target = NULL;
}
void vui_files(vui_window *w) {
  static IDropTargetVtbl does = {ask, add, release, enter, over, leave, let_go};
  static int begun;
  win_window *o = vui_win_of(w);
  if (!w->takes_files) {
    vui_no_files(o);
    return;
  }
  // For this thread, as long as it lives. It fails where somebody made it one of COM's shared ones: it takes none then.
  if (!begun) begun = SUCCEEDED(OleInitialize(NULL));
  target *t = begun ? calloc(1, sizeof *t) : NULL;
  if (!t) return;
  t->com.lpVtbl = &does;
  t->users = 1;
  t->w = w;
  if (SUCCEEDED(RegisterDragDrop(o->hwnd, &t->com))) o->target = &t->com;
  else release(&t->com);
}
