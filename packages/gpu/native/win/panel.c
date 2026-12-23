// gpu (internal): the surface of a see-through window. DXGI gives a window's own swap chain no alpha; one that
// DirectComposition shows in the window has it. wgpu makes such a chain for WinUI's SwapChainPanel, and hands it to the panel's
// `ISwapChainPanelNative`: this one, whose only work is to show it. (wgpu can do all of it, but for every window or none.)
#define COBJMACROS
#include <stdlib.h>
#include <windows.h>

#include "win.h"

// dcomp.h is for C++ only: what is used of it, by its place in the interfaces' tables.
typedef struct {
  void **does;
} com;
enum { RELEASE = 2, DEVICE_COMMIT = 3, DEVICE_TARGET = 6, DEVICE_VISUAL = 7, TARGET_ROOT = 3, VISUAL_CONTENT = 15 };
#define CALL(o, n, ...) ((HRESULT(STDMETHODCALLTYPE *)(__VA_ARGS__))((com *)(o))->does[n])
static void let_go(void *o) {
  if (o) CALL(o, RELEASE, void *)(o);
}

typedef struct {
  const void *const *does; // first: what wgpu gets points here
  LONG users;
  com *device, *target, *visual;
} panel;

// The chain is what the window shows from now on. NULL: nothing.
static HRESULT STDMETHODCALLTYPE show(panel *p, IUnknown *chain) {
  HRESULT r = CALL(p->visual, VISUAL_CONTENT, void *, void *)(p->visual, chain);
  return FAILED(r) ? r : CALL(p->device, DEVICE_COMMIT, void *)(p->device);
}
static HRESULT STDMETHODCALLTYPE ask(panel *p, REFIID id, void **out) {
  static const GUID unknown = {0, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}},
                    native = {0x63aad0b8, 0x7c24, 0x40ff, {0x85, 0xa8, 0x64, 0x0d, 0x94, 0x4c, 0xc3, 0x25}};
  *out = IsEqualGUID(id, &unknown) || IsEqualGUID(id, &native) ? p : NULL;
  if (!*out) return E_NOINTERFACE;
  InterlockedIncrement(&p->users);
  return S_OK;
}
static ULONG STDMETHODCALLTYPE add(panel *p) { return (ULONG)InterlockedIncrement(&p->users); }
static ULONG STDMETHODCALLTYPE release(panel *p) {
  LONG users = InterlockedDecrement(&p->users);
  if (users) return (ULONG)users;
  // The desktop would hold the chain a while longer, and with it a removed device.
  if (p->visual) show(p, NULL);
  let_go(p->visual);
  let_go(p->target);
  let_go(p->device);
  free(p);
  return 0;
}

int vgpu_win_clear(HWND window) { return (GetWindowLongW(window, GWL_EXSTYLE) & WS_EX_NOREDIRECTIONBITMAP) != 0; }

// All that can fail is done here, where it is an error; wgpu ends the process for one of `show`.
void *vgpu_win_panel(HWND window) {
  static const void *const does[] = {(void *)ask, (void *)add, (void *)release, (void *)show};
  static const GUID device = {0xC37EA93A, 0xE7AA, 0x450D, {0xB1, 0x6F, 0x97, 0x46, 0xCB, 0x04, 0x07, 0xF3}};
  HMODULE dcomp = LoadLibraryExW(L"dcomp.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32); // of Windows 8
  HRESULT(WINAPI * make)(IUnknown *, REFIID, void **) =
      dcomp ? (void *)GetProcAddress(dcomp, "DCompositionCreateDevice2") : NULL;
  panel *p = make ? calloc(1, sizeof *p) : NULL;
  if (!p) return NULL;
  p->does = does;
  p->users = 1;
  if (SUCCEEDED(make(NULL, &device, (void **)&p->device)) &&
      SUCCEEDED(CALL(p->device, DEVICE_TARGET, void *, HWND, BOOL, void **)(p->device, window, FALSE,
                                                                           (void **)&p->target)) &&
      SUCCEEDED(CALL(p->device, DEVICE_VISUAL, void *, void **)(p->device, (void **)&p->visual)) &&
      SUCCEEDED(CALL(p->target, TARGET_ROOT, void *, void *)(p->target, p->visual)))
    return p;
  release(p);
  return NULL;
}
void vgpu_win_panel_release(void *p) { release(p); }
