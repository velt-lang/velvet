// (internal) try-windows <program.exe> <folder>: starts a packaged program in that folder, on a desktop of its own that is never the
// one on the screen, and waits for its window to have a picture. Exit 0 when it had one, and no console window came with it; else
// it says why not, and 1. scripts/package/try-windows.sh builds it with the compiler that Velt fetched.
#ifndef UNICODE
#define UNICODE
#endif
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { WAIT_MS = 30000, ENOUGH = 100, ROOM = 4096 };

static HWND found;
static int consoles;
static BOOL CALLBACK look(HWND hwnd, LPARAM unused) {
  (void)unused;
  wchar_t name[64] = L"";
  GetClassNameW(hwnd, name, 64);
  if (!wcscmp(name, L"velvet window") && IsWindowVisible(hwnd)) found = hwnd;
  if (!wcscmp(name, L"ConsoleWindowClass")) consoles++;
  return TRUE;
}

static int by_number(const void *a, const void *b) {
  DWORD x = *(const DWORD *)a, y = *(const DWORD *)b;
  return x < y ? -1 : x > y;
}
// How many colours a window shows; 0 when it can't be asked.
static int colours(HWND hwnd) {
  RECT r;
  if (!GetClientRect(hwnd, &r) || r.right < 1 || r.bottom < 1) return 0;
  BITMAPINFO info = {.bmiHeader = {.biSize = sizeof info.bmiHeader, .biWidth = r.right, .biHeight = -r.bottom, .biPlanes = 1, .biBitCount = 32}};
  HDC screen = GetDC(NULL), into = CreateCompatibleDC(screen);
  DWORD *dots = NULL;
  HBITMAP picture = CreateDIBSection(screen, &info, DIB_RGB_COLORS, (void **)&dots, NULL, 0);
  int n = 0;
  if (picture) {
    HGDIOBJ before = SelectObject(into, picture);
    // 2: PW_RENDERFULLCONTENT, also what the graphics card drew.
    if (PrintWindow(hwnd, into, PW_CLIENTONLY | 2)) {
      GdiFlush();
      size_t all = (size_t)r.right * (size_t)r.bottom;
      for (size_t i = 0; i < all; i++) dots[i] &= 0xFFFFFF;
      qsort(dots, all, sizeof *dots, by_number);
      n = 1;
      for (size_t i = 1; i < all; i++) n += dots[i] != dots[i - 1];
    }
    SelectObject(into, before);
    DeleteObject(picture);
  }
  DeleteDC(into);
  ReleaseDC(NULL, screen);
  return n;
}

int wmain(int argc, wchar_t **argv) {
  if (argc != 3) return puts("usage: try-windows <program.exe> <folder>"), 2;
  // What a checkout sets would hide what is missing.
  static const wchar_t *const ours[] = {L"VELVET_WGPU_LIB", L"VELVET_ROOT", L"VELVET_PICTURES"};
  for (size_t i = 0; i < sizeof ours / sizeof *ours; i++) SetEnvironmentVariableW(ours[i], NULL);
  SetEnvironmentVariableW(L"VELVET_SETTINGS", L"none"); // nobody's settings are changed
  SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX); // the program has it from here: no box waits for a press
  HDESK own = CreateDesktopW(L"velvet package", NULL, NULL, 0, GENERIC_ALL, NULL);
  if (!own || !SetThreadDesktop(own)) return printf("no desktop: %lu\n", GetLastError()), 1;
  // It ends with this one, whatever happens.
  HANDLE job = CreateJobObjectW(NULL, NULL);
  JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits = {.BasicLimitInformation = {.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE}};
  SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof limits);
  wchar_t line[ROOM], desktop[] = L"velvet package";
  if (_snwprintf(line, ROOM, L"\"%ls\"", argv[1]) < 0) return puts("too long a path"), 1;
  STARTUPINFOW how = {.cb = sizeof how, .lpDesktop = desktop};
  PROCESS_INFORMATION it;
  // Nothing is handed on, so it has no output, as after a double click.
  if (!CreateProcessW(argv[1], line, NULL, NULL, FALSE, CREATE_SUSPENDED, NULL, argv[2], &how, &it)) {
    return printf("it can't be started: %lu\n", GetLastError()), 1;
  }
  AssignProcessToJobObject(job, it.hProcess);
  ResumeThread(it.hThread);
  int most = 0;
  for (ULONGLONG end = GetTickCount64() + WAIT_MS; GetTickCount64() < end;) {
    if (WaitForSingleObject(it.hProcess, 100) == WAIT_OBJECT_0) {
      DWORD code = 0;
      GetExitCodeProcess(it.hProcess, &code);
      return printf("it ended: %lx\n", code), 1;
    }
    found = NULL;
    EnumDesktopWindows(own, look, 0);
    if (consoles) return puts("it opened a console window"), 1;
    int n = found ? colours(found) : 0;
    if (n > most) most = n;
    if (n > ENOUGH) return printf("%d colours\n", n), 0;
  }
  return printf(found ? "no picture: %d colours\n" : "no window\n", most), 1;
}
