// platform (internal), Windows: how large the user wants text, "Text size" in Windows' settings for accessibility. Windows says
// it by UISettings.TextScaleFactor, 1 to 2.25, and tells a change on a thread of its own: the number is kept here, and the
// loop's window hands the news to the first thread. The interfaces are written out as far as they are used, so that the
// program needs no library that an older Windows lacks: there the size is 1.
#include "win.h"

// Windows.UI.ViewManagement.IUISettings2, and the handler that its event wants, TypedEventHandler<UISettings, Object>.
typedef struct settings settings;
typedef struct hearer hearer;
typedef struct {
  HRESULT(WINAPI *asked)(settings *, const GUID *, void **);
  ULONG(WINAPI *hold)(settings *);
  ULONG(WINAPI *let_go)(settings *);
  void *iids, *class_name, *trust; // of IInspectable, unused
  HRESULT(WINAPI *text_scale)(settings *, double *);
  HRESULT(WINAPI *hear)(settings *, hearer *, int64_t *token);
  HRESULT(WINAPI *hear_no_more)(settings *, int64_t token);
} settings_calls;
struct settings {
  const settings_calls *calls;
};
typedef struct {
  HRESULT(WINAPI *asked)(hearer *, const GUID *, void **);
  ULONG(WINAPI *hold)(hearer *);
  ULONG(WINAPI *let_go)(hearer *);
  HRESULT(WINAPI *told)(hearer *, void *from, void *what);
} hearer_calls;
struct hearer {
  const hearer_calls *calls;
};
static const GUID SETTINGS = {0xbad82401, 0x2721, 0x44f9, {0xbb, 0x91, 0x2b, 0xb2, 0x28, 0xbe, 0x44, 0x2f}};
static const GUID HEARER = {0x2dbdba9d, 0x20da, 0x519d, {0x90, 0x78, 0x09, 0xf8, 0x35, 0xbc, 0x5b, 0xc7}};
static const GUID UNKNOWN = {0x00000000, 0x0000, 0x0000, {0xc0, 0, 0, 0, 0, 0, 0, 0x46}};
// "Call me on any thread": without it Windows would want a way to carry the call to the thread that asked.
static const GUID AGILE = {0x94ea2b94, 0xe9cc, 0x49e0, {0xc0, 0xff, 0xee, 0x64, 0xca, 0x8f, 0x5b, 0x90}};

// In thousandths, so that any thread reads it whole. 0: not asked yet.
static LONG kept;
static settings *of_windows; // kept for good: it tells for as long as the program runs

static LONG thousandths(double times) { return times > 0 && times < 1000 ? (LONG)(times * 1000 + 0.5) : 1000; }
void vui_win_text_size_told(double times) {
  InterlockedExchange(&kept, thousandths(times));
  HWND to = __atomic_load_n(&vui_hub, __ATOMIC_SEQ_CST);
  if (to) PostMessageW(to, VUI_WISHES, 0, 0);
}

static HRESULT WINAPI asked(hearer *h, const GUID *of, void **out) {
  if (!out) return E_POINTER;
  int ours = IsEqualGUID(of, &HEARER) || IsEqualGUID(of, &UNKNOWN) || IsEqualGUID(of, &AGILE);
  *out = ours ? h : NULL;
  return ours ? S_OK : E_NOINTERFACE;
}
// It is never freed: one for the program.
static ULONG WINAPI hold(hearer *h) {
  (void)h;
  return 2;
}
static ULONG WINAPI let_go(hearer *h) {
  (void)h;
  return 1;
}
static HRESULT WINAPI told(hearer *h, void *from, void *what) {
  (void)h, (void)from, (void)what;
  double times = 1;
  if (of_windows && SUCCEEDED(of_windows->calls->text_scale(of_windows, &times))) vui_win_text_size_told(times);
  return S_OK;
}
static const hearer_calls hearing = {asked, hold, let_go, told};
static hearer one = {&hearing};

// Windows' settings as an object, NULL where this Windows has none. The thread is left with COM begun, as the first thread
// is anyway once something is dragged or read aloud.
static settings *made(void) {
  typedef HRESULT(WINAPI * text_fn)(const wchar_t *, UINT32, void **);
  typedef HRESULT(WINAPI * free_fn)(void *);
  typedef HRESULT(WINAPI * make_fn)(void *, IUnknown **);
  HMODULE com = LoadLibraryExW(L"combase.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
  if (!com) return NULL;
  text_fn text = (text_fn)(void *)GetProcAddress(com, "WindowsCreateString");
  free_fn done = (free_fn)(void *)GetProcAddress(com, "WindowsDeleteString");
  make_fn make = (make_fn)(void *)GetProcAddress(com, "RoActivateInstance");
  if (!text || !done || !make) return NULL;
  static const wchar_t name[] = L"Windows.UI.ViewManagement.UISettings";
  void *named = NULL;
  IUnknown *any = NULL;
  settings *is = NULL;
  CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE); // or it is begun already, in whatever way
  if (FAILED(text(name, (UINT32)(sizeof name / sizeof *name - 1), &named))) return NULL;
  if (SUCCEEDED(make(named, &any)) && any) {
    if (FAILED(any->lpVtbl->QueryInterface(any, &SETTINGS, (void **)&is))) is = NULL;
    any->lpVtbl->Release(any);
  }
  done(named);
  return is;
}

int32_t vui_win_text_size_known(void) { return of_windows != NULL; }

double vui_os_text_scale(void) {
  LONG is = InterlockedCompareExchange(&kept, 0, 0);
  if (is) return is / 1000.0;
  // The first time, on the first thread (`vui_begin`).
  double times = 1;
  settings *s = made();
  if (s && SUCCEEDED(s->calls->text_scale(s, &times))) {
    int64_t token = 0;
    of_windows = s;
    s->calls->hear(s, &one, &token);
  } else if (s) {
    s->calls->let_go(s);
  }
  // (Something told may have come first: a test's.)
  InterlockedCompareExchange(&kept, thousandths(times), 0);
  return InterlockedCompareExchange(&kept, 0, 0) / 1000.0;
}
