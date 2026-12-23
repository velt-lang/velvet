// os.h on Windows: wgpu on Direct3D 12, a surface from an HWND, and DXGI's count of the memory.
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <initguid.h>
#include <windows.h>
#include <dxgi1_4.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#include "../gpu.h"
#include "../os.h"
#include "dlfcn.h"

enum { ROOM = 32768 }; // the longest path there is

static char why[512];

char *dlerror(void) { return why; }
static void say_why(DWORD code) {
  wchar_t text[256];
  DWORD n = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, code, 0, text, 256, NULL);
  while (n && text[n - 1] <= L' ') n--; // its line end
  int m = WideCharToMultiByte(CP_UTF8, 0, text, (int)n, why, sizeof why - 1, NULL, NULL);
  why[m] = 0;
  if (!m) snprintf(why, sizeof why, "error %lu", code);
}

// Beside the program: `dlopen` below looks there for a bare name.
const char *const vgpu_os_libraries[] = {"wgpu_native.dll", NULL};

void *dlopen(const char *path, int flags) {
  (void)flags;
  static wchar_t given[ROOM], full[ROOM]; // `vgpu_open` is called on one thread
  if (strpbrk(path, "/\\")) {
    // Whole, so that what the library itself needs is looked for beside it.
    if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, given, ROOM) || !GetFullPathNameW(given, ROOM, full, NULL)) {
      say_why(GetLastError());
      return NULL;
    }
  } else {
    DWORD n = GetModuleFileNameW(NULL, full, ROOM);
    while (n && full[n - 1] != L'\\') n--;
    if (n + 20 > ROOM) return NULL;
    wcscpy(full + n, L"wgpu_native.dll");
  }
  HMODULE lib = LoadLibraryExW(full, NULL, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
  if (!lib) say_why(GetLastError());
  return lib;
}
void *dlsym(void *library, const char *name) { return (void *)GetProcAddress(library, name); }

WGPUSurface vgpu_os_surface(const vgpu_functions *w, WGPUInstance instance, void *handle) {
  if (!IsWindow(handle)) return NULL;
  WGPUSurfaceSourceWindowsHWND src = {.chain = {.sType = WGPUSType_SurfaceSourceWindowsHWND},
                                      .hinstance = GetModuleHandleW(NULL), .hwnd = handle};
  WGPUSurfaceDescriptor d = {.nextInChain = &src.chain};
  return w->InstanceCreateSurface(instance, &d);
}
// Nothing to do: wgpu itself waits at most a second for a swap chain.
void vgpu_os_configured(void *handle) { (void)handle; }

// DXGI counts per process and adapter, and the process uses one, so the sum is that one's.
int64_t vgpu_os_memory(void *metal) {
  (void)metal;
  static IDXGIFactory1 *factory;
  if (!factory && FAILED(CreateDXGIFactory1(&IID_IDXGIFactory1, (void **)&factory))) return 0;
  int64_t sum = 0;
  IDXGIAdapter1 *a;
  for (UINT i = 0; SUCCEEDED(IDXGIFactory1_EnumAdapters1(factory, i, &a)); i++) {
    IDXGIAdapter3 *more;
    if (SUCCEEDED(IDXGIAdapter1_QueryInterface(a, &IID_IDXGIAdapter3, (void **)&more))) {
      // Its own memory, and the system's that it uses.
      for (int from = DXGI_MEMORY_SEGMENT_GROUP_LOCAL; from <= DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL; from++) {
        DXGI_QUERY_VIDEO_MEMORY_INFO info;
        if (SUCCEEDED(IDXGIAdapter3_QueryVideoMemoryInfo(more, 0, (DXGI_MEMORY_SEGMENT_GROUP)from, &info))) {
          sum += (int64_t)info.CurrentUsage;
        }
      }
      IDXGIAdapter3_Release(more);
    }
    IDXGIAdapter1_Release(a);
  }
  return sum;
}

// A window that is never shown, of a class of its own.
void *vgpu_test_layer(void) {
  HINSTANCE us = GetModuleHandleW(NULL);
  WNDCLASSEXW c = {.cbSize = sizeof c, .lpfnWndProc = DefWindowProcW, .hInstance = us, .lpszClassName = L"vgpu test"};
  RegisterClassExW(&c); // again: it is there already
  return CreateWindowExW(0, c.lpszClassName, L"", WS_POPUP, 0, 0, 64, 64, NULL, NULL, us, NULL);
}
// Always: see `vgpu_os_configured`.
int32_t vgpu_test_gives_up(void *layer) {
  (void)layer;
  return 1;
}
