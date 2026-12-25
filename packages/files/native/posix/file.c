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

vfiles_file *vfiles_open(const char *path) {
  // Without O_NONBLOCK a pipe would be waited for until somebody writes to it.
  int fd = open(path, O_RDONLY | O_CLOEXEC | O_NONBLOCK);
  struct stat is;
  vfiles_file *f = fd >= 0 && !fstat(fd, &is) && S_ISREG(is.st_mode) ? malloc(sizeof *f) : NULL;
  if (f) {
    f->fd = fd;
  } else if (fd >= 0) {
    close(fd);
  }
  return f;
}
int64_t vfiles_size(vfiles_file *f) {
  struct stat is;
  return fstat(f->fd, &is) ? -1 : (int64_t)is.st_size;
}
int64_t vfiles_read(vfiles_file *f, int64_t at, uint8_t *into, int64_t count) {
  int64_t done = 0;
  while (done < count) {
    ssize_t n = pread(f->fd, into + done, (size_t)(count - done), (off_t)(at + done));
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
