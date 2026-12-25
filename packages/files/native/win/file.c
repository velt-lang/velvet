// A file's bytes on Windows (files.h).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <stdlib.h>
#include <wchar.h>

#include "../files.h"

struct vfiles_file {
  HANDLE file;
};

// `path` as the system takes it, to be freed; NULL: it can't be so. A long one is made whole and gets the mark that lifts the limit of
// 260 letters, which every older program still has.
static wchar_t *wide_of(const char *path) {
  const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, NULL, 0);
  wchar_t *wide = length > 0 ? malloc(sizeof *wide * (size_t)length) : NULL;
  if (!wide || MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, wide, length) <= 0) {
    free(wide);
    return NULL;
  }
  if (wcsncmp(wide, L"\\\\?\\", 4) == 0) {
    return wide;
  }
  const DWORD room = GetFullPathNameW(wide, 0, NULL, NULL);
  if (room < MAX_PATH) {
    return wide;
  }
  // "\\?\" before "C:\…", "\\?\UNC" in place of the first of the two strokes of "\\server\…".
  wchar_t *whole = malloc(sizeof *whole * ((size_t)room + 8));
  if (whole) {
    wchar_t *rest = whole + 8;
    const DWORD got = GetFullPathNameW(wide, room, rest, NULL);
    if (got == 0 || got >= room) {
      free(whole);
      whole = NULL;
    } else if (rest[0] == L'\\' && rest[1] == L'\\') {
      wmemcpy(whole, L"\\\\?\\UNC", 7);
      wmemmove(whole + 7, rest + 1, (size_t)got);
    } else {
      wmemcpy(whole, L"\\\\?\\", 4);
      wmemmove(whole + 4, rest, (size_t)got + 1);
    }
  }
  free(wide);
  return whole;
}

vfiles_file *vfiles_open(const char *path) {
  wchar_t *wide = wide_of(path);
  vfiles_file *f = malloc(sizeof *f);
  HANDLE file = INVALID_HANDLE_VALUE;
  if (wide && f) {
    // Others may write to it, put another in its place or delete it meanwhile, as on the other systems.
    file = CreateFileW(wide, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                       OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
  }
  free(wide);
  if (file == INVALID_HANDLE_VALUE || GetFileType(file) != FILE_TYPE_DISK) {
    if (file != INVALID_HANDLE_VALUE) {
      CloseHandle(file);
    }
    free(f);
    return NULL;
  }
  f->file = file;
  return f;
}
int64_t vfiles_size(vfiles_file *f) {
  LARGE_INTEGER size;
  return GetFileSizeEx(f->file, &size) ? (int64_t)size.QuadPart : -1;
}
int64_t vfiles_read(vfiles_file *f, int64_t at, uint8_t *into, int64_t count) {
  int64_t done = 0;
  while (done < count) {
    const int64_t left = count - done, place = at + done;
    OVERLAPPED from = {0};
    from.Offset = (DWORD)(place & 0xffffffff);
    from.OffsetHigh = (DWORD)(place >> 32);
    DWORD n = 0;
    if (!ReadFile(f->file, into + done, left < 1 << 20 ? (DWORD)left : 1 << 20, &n, &from)) {
      if (GetLastError() == ERROR_HANDLE_EOF) {
        break;
      }
      return -1;
    }
    if (n == 0) {
      break;
    }
    done += n;
  }
  return done;
}
void vfiles_close(vfiles_file *f) {
  CloseHandle(f->file);
  free(f);
}
