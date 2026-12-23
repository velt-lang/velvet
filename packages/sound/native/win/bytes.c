// A file's bytes on Windows (sound.h, `vsnd_bytes_…`).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <stdlib.h>

#include "../sound.h"

struct vsnd_bytes {
  HANDLE file;
};

vsnd_bytes *vsnd_bytes_open(const char *path) {
  int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, NULL, 0);
  wchar_t *wide = length > 0 ? malloc(sizeof *wide * (size_t)length) : NULL;
  vsnd_bytes *b = malloc(sizeof *b);
  HANDLE file = INVALID_HANDLE_VALUE;
  if (wide && b && MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, wide, length) > 0) {
    // Others may write to it, put another in its place or delete it meanwhile, as on the other systems.
    file = CreateFileW(wide, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                       OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
  }
  free(wide);
  if (file == INVALID_HANDLE_VALUE || GetFileType(file) != FILE_TYPE_DISK) {
    if (file != INVALID_HANDLE_VALUE) {
      CloseHandle(file);
    }
    free(b);
    return NULL;
  }
  b->file = file;
  return b;
}
int64_t vsnd_bytes_size(vsnd_bytes *b) {
  LARGE_INTEGER size;
  return GetFileSizeEx(b->file, &size) ? (int64_t)size.QuadPart : -1;
}
int64_t vsnd_bytes_read(vsnd_bytes *b, int64_t at, uint8_t *into, int64_t count) {
  int64_t done = 0;
  while (done < count) {
    const int64_t left = count - done, place = at + done;
    OVERLAPPED from = {0};
    from.Offset = (DWORD)(place & 0xffffffff);
    from.OffsetHigh = (DWORD)(place >> 32);
    DWORD n = 0;
    if (!ReadFile(b->file, into + done, left < 1 << 20 ? (DWORD)left : 1 << 20, &n, &from)) {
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
void vsnd_bytes_close(vsnd_bytes *b) {
  CloseHandle(b->file);
  free(b);
}
