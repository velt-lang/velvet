// os.h on Windows: wgpu on Direct3D 12, a surface from an HWND, and DXGI's count of the memory.
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <initguid.h>
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#include "../gpu.h"
#include "../os.h"
#include "win.h"

enum { ROOM = 32768 }; // the longest path there is

static char why[512];

const char *vgpu_os_why(void) { return why; }
static void say_why(DWORD code) {
  wchar_t text[256];
  DWORD n = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, code, 0, text, 256, NULL);
  while (n && text[n - 1] <= L' ') n--; // its line end
  int m = WideCharToMultiByte(CP_UTF8, 0, text, (int)n, why, sizeof why - 1, NULL, NULL);
  why[m] = 0;
  if (!m) snprintf(why, sizeof why, "error %lu", code);
}

void *vgpu_os_open(const char *path) {
  static wchar_t given[ROOM], full[ROOM]; // it is called on one thread
  if (path[0]) {
    // Whole, so that what the library itself needs is looked for beside it.
    if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, given, ROOM) || !GetFullPathNameW(given, ROOM, full, NULL)) {
      say_why(GetLastError());
      return NULL;
    }
  } else {
    DWORD n = GetModuleFileNameW(NULL, full, ROOM);
    while (n && full[n - 1] != L'\\') n--;
    if (n + 20 > ROOM) {
      say_why(ERROR_FILENAME_EXCED_RANGE);
      return NULL;
    }
    wcscpy(full + n, L"wgpu_native.dll");
  }
  HMODULE lib = LoadLibraryExW(full, NULL, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
  if (!lib) {
    char only[sizeof why];
    say_why(GetLastError());
    strcpy(only, why);
    // Windows doesn't say which file it was; one with a very long path stays unsaid.
    const char *file = path[0] ? path : "wgpu_native.dll";
    if (strlen(file) + strlen(only) + 3 <= sizeof why) snprintf(why, sizeof why, "%s: %s", file, only);
  }
  return lib;
}
void *vgpu_os_find(void *library, const char *name) {
  void *f = (void *)GetProcAddress(library, name);
  if (!f) say_why(GetLastError());
  return f;
}

// Not Vulkan too: which one ran would depend on the driver.
WGPUInstanceBackend vgpu_os_backends(void) { return WGPUInstanceBackend_DX12; }

WGPUSurface vgpu_os_surface(const vgpu_functions *w, WGPUInstance instance, void *handle) {
  if (!IsWindow(handle)) return NULL;
  if (vgpu_win_clear(handle)) {
    void *panel = vgpu_win_panel(handle);
    if (!panel) return NULL;
    WGPUSurfaceSourceSwapChainPanel of = {.chain = {.sType = (WGPUSType)WGPUSType_SurfaceSourceSwapChainPanel},
                                          .panelNative = panel};
    WGPUSurface s = w->InstanceCreateSurface(instance, &(WGPUSurfaceDescriptor){.nextInChain = &of.chain});
    vgpu_win_panel_release(panel); // the surface holds it
    return s;
  }
  WGPUSurfaceSourceWindowsHWND src = {.chain = {.sType = WGPUSType_SurfaceSourceWindowsHWND},
                                      .hinstance = GetModuleHandleW(NULL), .hwnd = handle};
  WGPUSurfaceDescriptor d = {.nextInChain = &src.chain};
  return w->InstanceCreateSurface(instance, &d);
}
// Hidden ones are drawn to as well; a minimised one has no size.
int32_t vgpu_os_visible(void *handle) { return IsWindow(handle) && !IsIconic(handle); }
WGPUCompositeAlphaMode vgpu_os_clear(void) { return WGPUCompositeAlphaMode_Premultiplied; }
// A window has one swap chain at most. Untried: letting go of a surface that still has a lost device's frame.
int32_t vgpu_os_one_surface(void) { return 1; }
int32_t vgpu_os_second_surface(const char *driver) {
  (void)driver;
  return 0;
}
// DXGI refuses every swap chain where nothing is ever shown, as in a service (DXGI_ERROR_NOT_CURRENTLY_AVAILABLE).
int32_t vgpu_os_presentable(void *handle, char *reason, size_t size) {
  USEROBJECTFLAGS station = {0};
  if (!IsWindow(handle)) {
    snprintf(reason, size, "the window is gone");
    return 0;
  }
  if (GetUserObjectInformationW(GetProcessWindowStation(), UOI_FLAGS, &station, sizeof station, NULL) &&
      !(station.dwFlags & WSF_VISIBLE)) {
    snprintf(reason, size, "this program runs where nothing is shown: nobody is logged on there");
    return 0;
  }
  return 1;
}
// Nothing to do: wgpu itself waits at most a second for a swap chain.
void vgpu_os_configured(void *handle) { (void)handle; }
// Nor here: DXGI stretches a frame of another size to the window.
void vgpu_os_sizing(void *handle, int32_t width, int32_t height) { (void)handle; (void)width; (void)height; }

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
int32_t vgpu_test_opaque(void *layer) {
  (void)layer;
  return -1;
}
// Always: see `vgpu_os_configured`.
int32_t vgpu_test_gives_up(void *layer) {
  (void)layer;
  return 1;
}

// Sleep() and nanosleep() know whole milliseconds only, and take less for none. This one is of Windows 10 1803.
void vgpu_os_nap(void) {
  static HANDLE timer;
  if (!timer) timer = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
  LARGE_INTEGER due = {.QuadPart = -1000}; // 0.1 ms, in steps of 100 ns from now
  if (timer && SetWaitableTimer(timer, &due, 0, NULL, NULL, FALSE)) WaitForSingleObject(timer, INFINITE);
  else Sleep(1);
}

// Direct3D gives a program one device for each GPU, so asking for one gives wgpu's. It must be let go of with the
// rest: while anything of a removed device is held, there is no new one on that GPU. (Of two GPUs of one name the
// first is watched. If wgpu has the other, a loss is known by the first call that fails.)
static ID3D12Device5 *watched;
void vgpu_os_watch(const char *adapter) {
  if (watched) ID3D12Device5_Release(watched);
  watched = NULL;
  HMODULE d3d = adapter ? LoadLibraryExW(L"d3d12.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32) : NULL;
  PFN_D3D12_CREATE_DEVICE make = d3d ? (PFN_D3D12_CREATE_DEVICE)(void *)GetProcAddress(d3d, "D3D12CreateDevice") : NULL;
  IDXGIFactory1 *factory;
  if (!make || FAILED(CreateDXGIFactory1(&IID_IDXGIFactory1, (void **)&factory))) return;
  IDXGIAdapter1 *a;
  for (UINT i = 0; !watched && SUCCEEDED(IDXGIFactory1_EnumAdapters1(factory, i, &a)); i++) {
    DXGI_ADAPTER_DESC1 d;
    char name[512];
    if (SUCCEEDED(IDXGIAdapter1_GetDesc1(a, &d)) &&
        WideCharToMultiByte(CP_UTF8, 0, d.Description, -1, name, sizeof name, NULL, NULL) && !strcmp(name, adapter)) {
      make((IUnknown *)a, D3D_FEATURE_LEVEL_11_0, &IID_ID3D12Device5, (void **)&watched);
    }
    IDXGIAdapter1_Release(a);
  }
  IDXGIFactory1_Release(factory);
}
int32_t vgpu_os_removed(char *reason, size_t size) {
  HRESULT why = watched ? ID3D12Device5_GetDeviceRemovedReason(watched) : S_OK;
  if (why == S_OK) return 0;
  snprintf(reason, size, "Windows took it away (%08lx)", (unsigned long)why);
  return 1;
}
int32_t vgpu_test_remove(void) {
  if (!watched) return 0;
  ID3D12Device5_RemoveDevice(watched);
  return 1;
}
