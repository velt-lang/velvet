// gpu (internal): what a see-through window shows of the window behind it, which no test in Velt can ask: its windows aren't
// made to be seen through. Two small windows for a second or two, without the keyboard; it reads their pixels from the screen.
// win.test.velt builds and runs it. Prints what doesn't hold, and gives 1; 77: nothing is shown where it runs.
#include <windows.h>
#include <dwmapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gpu.h"

static int wrong;
#define HOLDS(what) ((what) ? (void)0 : (void)(wrong = 1, printf("%d: %s (%s)\n", __LINE__, #what, vgpu_error())))

enum { LEFT = 60, TOP = 60, SIDE = 64 };
static HWND window(const wchar_t *class, DWORD more) {
  HWND w = CreateWindowExW(more | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TOPMOST, class, L"", WS_POPUP, LEFT, TOP, SIDE,
                           SIDE, NULL, NULL, GetModuleHandleW(NULL), NULL);
  if (more & WS_EX_LAYERED) SetLayeredWindowAttributes(w, 0, 255, LWA_ALPHA);
  SetWindowPos(w, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
  return w;
}
static int near_to(int a, int b) { return abs(a - b) <= 3; }

// Draws the window full of a half see-through blue, and waits until the screen has that colour.
static int shows(vgpu_surface *s, int red, int green, int blue) {
  COLORREF is = 0;
  for (ULONGLONG end = GetTickCount64() + 5000; GetTickCount64() < end;) {
    for (MSG m; PeekMessageW(&m, NULL, 0, 0, PM_REMOVE);) DispatchMessageW(&m);
    vgpu_texture *t = vgpu_surface_acquire(s);
    if (t) {
      vgpu_pass_desc into = {.color = t, .clear = 1, .b = 0.5, .a = 0.5};
      vgpu_pass_begin(&into);
      vgpu_pass_end();
      vgpu_submit();
      vgpu_surface_present(s);
    }
    DwmFlush();
    HDC screen = GetDC(NULL);
    is = GetPixel(screen, LEFT + SIDE / 2, TOP + SIDE / 2);
    ReleaseDC(NULL, screen);
    if (near_to(GetRValue(is), red) && near_to(GetGValue(is), green) && near_to(GetBValue(is), blue)) return 1;
  }
  printf("  the screen has %d %d %d\n", GetRValue(is), GetGValue(is), GetBValue(is));
  return 0;
}
static int configure(vgpu_surface *s, int clear) {
  return vgpu_surface_configure(s, SIDE, SIDE, VGPU_FORMAT_BGRA8, 1, 2, clear);
}

int main(void) {
  USEROBJECTFLAGS station = {0};
  GetUserObjectInformationW(GetProcessWindowStation(), UOI_FLAGS, &station, sizeof station, NULL);
  if (!(station.dwFlags & WSF_VISIBLE)) return 77;
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  const char *library = getenv("VELVET_WGPU_LIB");
  if (vgpu_open(library ? library : "", NULL)) return printf("%s\n", vgpu_error()), 1;
  WNDCLASSW green = {.lpfnWndProc = DefWindowProcW, .lpszClassName = L"green", .hbrBackground = CreateSolidBrush(RGB(0, 255, 0))};
  WNDCLASSW ours = {.lpfnWndProc = DefWindowProcW, .lpszClassName = L"ours"};
  RegisterClassW(&green);
  RegisterClassW(&ours);
  window(L"green", 0);

  // An ordinary one says that it can't, where wgpu would end the program, and goes on.
  HWND w = window(L"ours", 0);
  vgpu_surface *s = vgpu_surface_new(w);
  HOLDS(s && configure(s, 1) && strstr(vgpu_error(), "nothing behind this window"));
  HOLDS(s && !configure(s, 0) && shows(s, 0, 0, 128));
  HOLDS(s && configure(s, 1) && shows(s, 0, 0, 128)); // a refusal leaves it as it was
  if (s) vgpu_surface_free(s);
  DestroyWindow(w);

  w = window(L"ours", WS_EX_NOREDIRECTIONBITMAP | WS_EX_LAYERED);
  s = vgpu_surface_new(w);
  if (!s) return printf("%s\n", vgpu_error()), 1;
  HOLDS(!configure(s, 1) && shows(s, 0, 127, 128));
  // It may change its mind, though the images it has are of one kind.
  HOLDS(!configure(s, 0) && shows(s, 0, 0, 128));
  HOLDS(!configure(s, 1) && shows(s, 0, 127, 128));
  // Its device goes, by us and by Windows: nothing of the window keeps the old one.
  vgpu_lose();
  HOLDS(!vgpu_reopen() && !configure(s, 1) && shows(s, 0, 127, 128));
  HOLDS(vgpu_test_remove() && vgpu_surface_acquire(s) == NULL && vgpu_lost());
  HOLDS(!vgpu_reopen() && !configure(s, 1) && shows(s, 0, 127, 128));
  vgpu_surface_free(s);
  // A window has room for one such surface: the first must have let go of it.
  s = vgpu_surface_new(w);
  HOLDS(s && !configure(s, 1) && shows(s, 0, 127, 128));
  if (s) vgpu_surface_free(s);
  HOLDS(vgpu_error_count() == 0);
  return wrong;
}
