// A file's bytes on macOS and Linux (files.h).
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../files.h"

struct vfiles_file {
  int fd;
};

// At once: macOS refuses more than 2 GB.
enum { STEP = 1 << 26 };

static int32_t reason(int error) {
  switch (error) {
    case ENOENT:
    case ENOTDIR:
    case ENAMETOOLONG:
    case ELOOP:
      return VFILES_NONE;
    case EACCES:
    case EPERM:
      return VFILES_DENIED;
    case EMFILE:
    case ENFILE:
      return VFILES_MANY;
    default:
      return VFILES_FAILS;
  }
}

vfiles_file *vfiles_open(const char *path, int32_t *why) {
  // Without O_NONBLOCK a pipe would be waited for until somebody writes to it.
  int fd = open(path, O_RDONLY | O_CLOEXEC | O_NONBLOCK);
  int32_t is_not = fd < 0 ? reason(errno) : 0;
  struct stat is;
  if (!is_not && fstat(fd, &is)) {
    is_not = VFILES_FAILS;
  } else if (!is_not && !S_ISREG(is.st_mode)) {
    is_not = VFILES_NONE;
  }
  vfiles_file *f = is_not ? NULL : malloc(sizeof *f);
  if (f) {
    f->fd = fd;
    return f;
  }
  if (fd >= 0) {
    close(fd);
  }
  if (why) {
    *why = is_not ? is_not : VFILES_FAILS;
  }
  return NULL;
}
int64_t vfiles_size(vfiles_file *f) {
  struct stat is;
  return fstat(f->fd, &is) ? -1 : (int64_t)is.st_size;
}
int64_t vfiles_read(vfiles_file *f, int64_t at, uint8_t *into, int64_t count) {
  int64_t done = 0;
  while (done < count) {
    const int64_t left = count - done;
    ssize_t n = pread(f->fd, into + done, (size_t)(left < STEP ? left : STEP), (off_t)(at + done));
    if (n == 0) {
      break;
    }
    if (n < 0 && errno != EINTR) {
      return -1;
    }
    done += n > 0 ? n : 0;
  }
  return done;
}
void vfiles_close(vfiles_file *f) {
  close(f->fd);
  free(f);
}
