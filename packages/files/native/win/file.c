// A file's bytes on Windows (files.h).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <stdlib.h>
#include <wchar.h>

#include "../files.h"

struct vfiles_file {
  HANDLE file;
};
struct vfiles_writer {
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
    // This form is taken as it stands, and "/" is no stroke between folders in it.
    for (wchar_t *w = wide; *w; w++) {
      *w = *w == L'/' ? L'\\' : *w;
    }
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

static int32_t reason(const wchar_t *wide, DWORD error) {
  switch (error) {
    case ERROR_FILE_NOT_FOUND:
    case ERROR_PATH_NOT_FOUND:
    case ERROR_INVALID_NAME:
    case ERROR_BAD_PATHNAME:
    case ERROR_BAD_NETPATH:
    case ERROR_BAD_NET_NAME:
      return VFILES_NONE;
    case ERROR_ACCESS_DENIED: {
      // So it says of a folder, too.
      const DWORD is = GetFileAttributesW(wide);
      return is != INVALID_FILE_ATTRIBUTES && (is & FILE_ATTRIBUTE_DIRECTORY) ? VFILES_NONE : VFILES_DENIED;
    }
    case ERROR_SHARING_VIOLATION:
    case ERROR_LOCK_VIOLATION:
    case ERROR_USER_MAPPED_FILE:
    case ERROR_WRITE_PROTECT:
      return VFILES_DENIED;
    case ERROR_TOO_MANY_OPEN_FILES:
      return VFILES_MANY;
    case ERROR_DISK_FULL:
    case ERROR_HANDLE_DISK_FULL:
    case ERROR_DISK_QUOTA_EXCEEDED:
      return VFILES_FULL;
    default:
      return VFILES_FAILS;
  }
}

vfiles_file *vfiles_open(const char *path, int32_t *why) {
  wchar_t *wide = wide_of(path);
  vfiles_file *f = malloc(sizeof *f);
  HANDLE file = INVALID_HANDLE_VALUE;
  int32_t is_not = VFILES_FAILS;
  if (wide && f) {
    // Others may write to it, put another in its place or delete it meanwhile, as on the other systems.
    file = CreateFileW(wide, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                       OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    is_not = file == INVALID_HANDLE_VALUE ? reason(wide, GetLastError()) : 0;
  }
  if (!is_not && GetFileType(file) != FILE_TYPE_DISK) {
    CloseHandle(file);
    is_not = VFILES_NONE;
  }
  free(wide);
  if (is_not) {
    free(f);
    if (why) {
      *why = is_not;
    }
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

// Where something is written: a folder that has the name is in the way.
static int32_t refusal(DWORD error) { return error == ERROR_ACCESS_DENIED ? VFILES_DENIED : reason(NULL, error); }

vfiles_writer *vfiles_writer_open(const char *path, int32_t *why) {
  wchar_t *wide = wide_of(path);
  vfiles_writer *w = malloc(sizeof *w);
  HANDLE file = INVALID_HANDLE_VALUE;
  int32_t is_not = VFILES_FAILS;
  if (wide && w) {
    // Others may read it, and delete it, but not write into it as well.
    file = CreateFileW(wide, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_DELETE, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    is_not = file == INVALID_HANDLE_VALUE ? refusal(GetLastError()) : 0;
  }
  if (!is_not && GetFileType(file) != FILE_TYPE_DISK) {
    CloseHandle(file);
    is_not = VFILES_DENIED;
  }
  free(wide);
  if (is_not) {
    free(w);
    if (why) {
      *why = is_not;
    }
    return NULL;
  }
  w->file = file;
  return w;
}
int64_t vfiles_writer_write(vfiles_writer *w, const uint8_t *bytes, int64_t count) {
  DWORD n = 0;
  const DWORD some = count < 1 << 26 ? (DWORD)count : 1 << 26;
  return WriteFile(w->file, bytes, some, &n, NULL) ? (int64_t)n : refusal(GetLastError());
}
int32_t vfiles_writer_flush(vfiles_writer *w) {
  return FlushFileBuffers(w->file) ? 0 : refusal(GetLastError());
}
int32_t vfiles_writer_close(vfiles_writer *w) {
  const int32_t why = CloseHandle(w->file) ? 0 : refusal(GetLastError());
  free(w);
  return why;
}
int32_t vfiles_rename(const char *from, const char *to) {
  wchar_t *old = wide_of(from), *name = wide_of(to);
  int32_t why = VFILES_FAILS;
  if (old && name) {
    why = MoveFileExW(old, name, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) ? 0 : refusal(GetLastError());
  }
  free(old);
  free(name);
  return why;
}
int32_t vfiles_folder_flush(const char *path) {
  // Nobody can ask for it: `vfiles_rename` waits for its own.
  (void)path;
  return 0;
}
