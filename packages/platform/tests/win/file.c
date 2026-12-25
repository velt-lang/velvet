// platform (internal): Windows' own cases of files that are kept whole (native/win/file.c): another program has the lock
// and is ended, a scanner has the file open, one reads while it is replaced. What all systems have in common is tested in
// Velt. win.test.velt builds and runs it.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../native/win/win.h"
#include <shellapi.h>

static int wrong;
#define HOLDS(what) ((what) ? (void)0 : (void)(wrong = 1, printf("line %d: not %s\n", __LINE__, #what)))

static char folder[1024], file[1100], beside[1100], guard[1100];
static wchar_t *wide_file, *wide_beside;

// What is in the file: 1: `n` bytes, all of them `c`; 0: something else; -1: it couldn't be opened.
static int all_of(char c, DWORD n) {
  HANDLE f = CreateFileW(wide_file, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                         OPEN_EXISTING, 0, NULL);
  if (f == INVALID_HANDLE_VALUE) return -1;
  static char into[1 << 17];
  DWORD got = 0;
  ReadFile(f, into, sizeof into, &got, NULL);
  CloseHandle(f);
  if (got != n) return 0;
  for (DWORD i = 0; i < n; i++) if (into[i] != c) return 0;
  return 1;
}
static int nothing_beside(void) { return GetFileAttributesW(wide_beside) == INVALID_FILE_ATTRIBUTES; }

static void the_lock(const char *us) {
  int32_t error = 7;
  vui_guard *g = vui_file_lock(guard, &error);
  HOLDS(g && !error);
  error = 7;
  HOLDS(!vui_file_lock(guard, &error) && !error);
  vui_file_unlock(g);

  // Another program has it, and is ended while it does.
  char name[64];
  snprintf(name, sizeof name, "velvet file test %lu", GetCurrentProcessId());
  HANDLE has = CreateEventA(NULL, TRUE, FALSE, name);
  char line[4096];
  snprintf(line, sizeof line, "\"%s\" \"%s\" \"%s\"", us, name, guard);
  wchar_t *command = vui_wide(line);
  STARTUPINFOW si = {.cb = sizeof si};
  PROCESS_INFORMATION p;
  HOLDS(CreateProcessW(NULL, command, NULL, NULL, FALSE, 0, NULL, NULL, &si, &p));
  free(command);
  HOLDS(WaitForSingleObject(has, 10000) == WAIT_OBJECT_0);
  error = 7;
  HOLDS(!vui_file_lock(guard, &error) && !error);
  TerminateProcess(p.hProcess, 0);
  WaitForSingleObject(p.hProcess, 10000);
  g = NULL;
  for (double until = vui_now() + 10; !g && vui_now() < until; Sleep(1)) g = vui_file_lock(guard, &error);
  HOLDS(g);
  if (g) vui_file_unlock(g);
}

static HANDLE scanner;
static DWORD WINAPI scans(void *context) {
  (void)context;
  Sleep(30);
  CloseHandle(scanner);
  return 0;
}
static volatile LONG over, reads, halves, shut;
static DWORD WINAPI reader(void *context) {
  static char into[1 << 17];
  (void)context;
  while (!over) {
    HANDLE f = CreateFileW(wide_file, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                           OPEN_EXISTING, 0, NULL);
    InterlockedIncrement(&reads);
    if (f == INVALID_HANDLE_VALUE) {
      InterlockedIncrement(&shut);
      continue;
    }
    DWORD got = 0;
    BOOL ok = ReadFile(f, into, sizeof into, &got, NULL);
    CloseHandle(f);
    int whole = ok && got == (into[0] == 'a' ? 100000u : 90000u);
    for (DWORD i = 1; whole && i < got; i++) whole = into[i] == into[0];
    if (!whole) InterlockedIncrement(&halves);
  }
  return 0;
}

int main(int argc, char **argv) {
  int32_t error = 0;
  if (argc == 3) {
    HANDLE has = OpenEventA(EVENT_MODIFY_STATE, FALSE, argv[1]);
    int n;
    wchar_t **words = CommandLineToArgvW(GetCommandLineW(), &n); // argv has no å
    if (vui_file_lock(vui_narrow(words[2], (int)wcslen(words[2])), &error)) SetEvent(has);
    Sleep(20000);
    return 0;
  }
  char temp[600];
  wchar_t wide[600];
  GetTempPathW(600, wide);
  char *t = vui_narrow(wide, (int)wcslen(wide));
  snprintf(temp, sizeof temp, "%s", t);
  free(t);
  snprintf(folder, sizeof folder, "%svelvet f\xc3\xa5r %lu", temp, GetCurrentProcessId());
  snprintf(file, sizeof file, "%s/settings.json", folder);
  // (Where this program writes first.)
  snprintf(beside, sizeof beside, "%s/.velvet-%lu-0.new", folder, GetCurrentProcessId());
  snprintf(guard, sizeof guard, "%s/settings.lock", folder);
  wchar_t *wide_folder = vui_wide(folder), *wide_guard = vui_wide(guard);
  wide_file = vui_wide(file);
  wide_beside = vui_wide(beside);
  static char a[100000], b[90000];
  memset(a, 'a', sizeof a);
  memset(b, 'b', sizeof b);

  // No folder yet.
  HOLDS(vui_file_replace(file, a, 5) == ERROR_PATH_NOT_FOUND);
  HOLDS(!vui_file_lock(guard, &error) && error == ERROR_PATH_NOT_FOUND);
  char text[200];
  vui_file_error(ERROR_PATH_NOT_FOUND, text, sizeof text);
  HOLDS(strstr(text, " (3)") && !strchr(text, '\n'));
  CreateDirectoryW(wide_folder, NULL);

  the_lock(argv[0]);

  HOLDS(!vui_file_replace(file, a, 5) && all_of('a', 5) == 1 && nothing_beside());
  HOLDS(!vui_file_replace(file, b, 3) && all_of('b', 3) == 1 && nothing_beside());
  HOLDS(!vui_file_replace(file, b, 0) && all_of('b', 0) == 1);

  // What has that name already is somebody's, and stays as it was.
  FILE *left = _wfopen(wide_beside, L"wb");
  fwrite(a, 1, 5000, left);
  fclose(left);
  HOLDS(!vui_file_replace(file, b, 3) && all_of('b', 3) == 1);
  WIN32_FILE_ATTRIBUTE_DATA about = {0};
  HOLDS(GetFileAttributesExW(wide_beside, GetFileExInfoStandard, &about) && about.nFileSizeLow == 5000);
  DeleteFileW(wide_beside);

  // Somebody has it open and lets nobody take its place, for a moment.
  scanner = CreateFileW(wide_file, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
  HANDLE s = CreateThread(NULL, 0, scans, NULL, 0, NULL);
  HOLDS(!vui_file_replace(file, a, 5) && all_of('a', 5) == 1);
  WaitForSingleObject(s, INFINITE);

  // It may not be written: the old one is as it was.
  SetFileAttributesW(wide_file, FILE_ATTRIBUTE_READONLY);
  HOLDS(vui_file_replace(file, b, 3) == ERROR_ACCESS_DENIED && all_of('a', 5) == 1 && nothing_beside());
  SetFileAttributesW(wide_file, FILE_ATTRIBUTE_NORMAL);

  HOLDS(!vui_file_replace(file, a, sizeof a));
  HANDLE r = CreateThread(NULL, 0, reader, NULL, 0, NULL);
  int failed = 0;
  for (int i = 0; i < 100; i++) {
    if (vui_file_replace(file, i % 2 ? a : b, i % 2 ? sizeof a : sizeof b)) failed++;
  }
  over = 1;
  WaitForSingleObject(r, INFINITE);
  HOLDS(!failed && !halves && !shut && reads > 0);

  DeleteFileW(wide_file);
  DeleteFileW(wide_beside);
  DeleteFileW(wide_guard);
  HOLDS(RemoveDirectoryW(wide_folder));
  return wrong;
}
