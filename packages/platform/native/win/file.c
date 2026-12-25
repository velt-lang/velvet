// Files that are kept whole, and the lock for who writes them. On any thread: nothing here is shared between calls.
#include "win.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The lock is on the file's first byte, and the handle is the lock: Windows closes it when the program ends in any way.
vui_guard *vui_file_lock(const char *path, int32_t *error) {
  wchar_t *name = vui_wide(path);
  // Not to be deleted while it is open: the next one would make another, and have a lock of its own.
  HANDLE f = CreateFileW(name, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_ALWAYS,
                         FILE_ATTRIBUTE_NORMAL, NULL);
  *error = f == INVALID_HANDLE_VALUE ? (int32_t)GetLastError() : 0;
  free(name);
  if (f == INVALID_HANDLE_VALUE) return NULL;
  OVERLAPPED first = {0};
  if (LockFileEx(f, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, 1, 0, &first)) return (vui_guard *)f;
  DWORD why = GetLastError();
  *error = why == ERROR_LOCK_VIOLATION ? 0 : (int32_t)why;
  CloseHandle(f);
  return NULL;
}
void vui_file_unlock(vui_guard *g) {
  OVERLAPPED first = {0};
  UnlockFileEx((HANDLE)g, 0, 1, 0, &first); // closing does it too, but Windows doesn't say when
  CloseHandle((HANDLE)g);
}

// A virus scanner or an indexer opens what was just written, for some milliseconds: then it is tried again, for a tenth of
// a second. No access is what Windows says of that too, and of a file that may never be written: that one is told late.
enum { TRIES = 10, PAUSE = 10 };
static int again(int *tries) {
  DWORD e = GetLastError();
  if (e != ERROR_SHARING_VIOLATION && e != ERROR_ACCESS_DENIED && e != ERROR_USER_MAPPED_FILE) return 0;
  if (++*tries >= TRIES) return 0;
  Sleep(PAUSE);
  return 1;
}

// A new file in the same folder. What has a name there already is somebody's: it stays, and the next name is tried.
static HANDLE make_beside(const char *path, wchar_t **name) {
  size_t folder = strlen(path);
  while (folder && path[folder - 1] != '/' && path[folder - 1] != '\\') folder--;
  char *text = malloc(folder + 64);
  memcpy(text, path, folder);
  HANDLE f = INVALID_HANDLE_VALUE;
  DWORD error = ERROR_FILE_EXISTS;
  for (int n = 0; f == INVALID_HANDLE_VALUE && error == ERROR_FILE_EXISTS && n < 10000; n++) {
    snprintf(text + folder, 64, ".velvet-%lu-%d.new", GetCurrentProcessId(), n);
    *name = vui_wide(text);
    int tries = 0;
    do {
      f = CreateFileW(*name, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    } while (f == INVALID_HANDLE_VALUE && again(&tries));
    if (f == INVALID_HANDLE_VALUE) error = GetLastError(), free(*name);
  }
  free(text);
  if (f == INVALID_HANDLE_VALUE) SetLastError(error);
  return f;
}
static DWORD fill(HANDLE f, const char *data, uint64_t size) {
  DWORD error = 0;
  while (size && !error) {
    DWORD some = size > 1 << 30 ? 1 << 30 : (DWORD)size, n = 0;
    if (!WriteFile(f, data, some, &n, NULL)) error = GetLastError();
    data += n;
    size -= n;
  }
  // On the disk before it has the name: after a power cut there is the old file or the new one.
  if (!error && !FlushFileBuffers(f)) error = GetLastError();
  CloseHandle(f);
  return error;
}
int32_t vui_file_replace(const char *path, const void *data, uint64_t size) {
  wchar_t *from;
  HANDLE f = make_beside(path, &from);
  if (f == INVALID_HANDLE_VALUE) return (int32_t)GetLastError();
  wchar_t *to = vui_wide(path);
  DWORD error = fill(f, data, size);
  int tries = 0;
  while (!error && !MoveFileExW(from, to, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
    if (!again(&tries)) error = GetLastError();
  }
  if (error) DeleteFileW(from);
  free(to);
  free(from);
  return (int32_t)error;
}

void vui_file_error(int32_t error, char *text, int32_t size) {
  wchar_t said[512];
  DWORD length = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, (DWORD)error, 0, said,
                                sizeof said / sizeof *said, NULL);
  while (length && (said[length - 1] == L'\n' || said[length - 1] == L'\r' || said[length - 1] == L'.')) length--;
  char *utf8 = vui_narrow(said, (int)length);
  if (length) snprintf(text, (size_t)size, "%s (%d)", utf8, error);
  else snprintf(text, (size_t)size, "error %d", error);
  free(utf8);
}
