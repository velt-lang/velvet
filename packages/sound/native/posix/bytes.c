// A file's bytes on macOS and Linux (sound.h, `vsnd_bytes_…`).
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../sound.h"

struct vsnd_bytes {
  int fd;
};

vsnd_bytes *vsnd_bytes_open(const char *path) {
  // Without O_NONBLOCK a pipe would be waited for until somebody writes to it.
  int fd = open(path, O_RDONLY | O_CLOEXEC | O_NONBLOCK);
  struct stat is;
  vsnd_bytes *b = fd >= 0 && !fstat(fd, &is) && S_ISREG(is.st_mode) ? malloc(sizeof *b) : NULL;
  if (b) {
    b->fd = fd;
  } else if (fd >= 0) {
    close(fd);
  }
  return b;
}
int64_t vsnd_bytes_size(vsnd_bytes *b) {
  struct stat is;
  return fstat(b->fd, &is) ? -1 : (int64_t)is.st_size;
}
int64_t vsnd_bytes_read(vsnd_bytes *b, int64_t at, uint8_t *into, int64_t count) {
  int64_t done = 0;
  while (done < count) {
    ssize_t n = pread(b->fd, into + done, (size_t)(count - done), (off_t)(at + done));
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
void vsnd_bytes_close(vsnd_bytes *b) {
  close(b->fd);
  free(b);
}
