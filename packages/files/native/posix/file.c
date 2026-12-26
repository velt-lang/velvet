// A file's bytes on macOS and Linux (files.h).
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../files.h"

struct vfiles_file {
  int fd;
};
struct vfiles_writer {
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
    case EBUSY:
    case EROFS:
    case ETXTBSY:
      return VFILES_DENIED;
    case EMFILE:
    case ENFILE:
      return VFILES_MANY;
    case ENOSPC:
    case EDQUOT:
      return VFILES_FULL;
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

// Where something is written: what has the name and is no file is in the way.
static int32_t refusal(int error) {
  return error == EISDIR || error == ENXIO || error == EEXIST || error == ENOTEMPTY ? VFILES_DENIED : reason(error);
}

vfiles_writer *vfiles_writer_open(const char *path, int32_t *why) {
  // A pipe that nobody reads is refused at once with O_NONBLOCK, and one that somebody reads below.
  int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC | O_NONBLOCK, 0666);
  int32_t is_not = fd < 0 ? refusal(errno) : 0;
  struct stat is;
  if (!is_not && fstat(fd, &is)) {
    is_not = VFILES_FAILS;
  } else if (!is_not && !S_ISREG(is.st_mode) && !S_ISCHR(is.st_mode)) {
    // (A device takes bytes as a file does: with /dev/full the tests have a disk without room.)
    is_not = VFILES_DENIED;
  }
  vfiles_writer *w = is_not ? NULL : malloc(sizeof *w);
  if (w) {
    w->fd = fd;
    return w;
  }
  if (fd >= 0) {
    close(fd);
  }
  if (why) {
    *why = is_not ? is_not : VFILES_FAILS;
  }
  return NULL;
}
int64_t vfiles_writer_write(vfiles_writer *w, const uint8_t *bytes, int64_t count) {
  for (;;) {
    const ssize_t n = write(w->fd, bytes, (size_t)(count < STEP ? count : STEP));
    if (n >= 0) {
      return n;
    }
    if (errno != EINTR) {
      return reason(errno);
    }
  }
}
static int32_t onto_disk(int fd) {
  // (Both are asked again when a signal comes in between.)
  int failed;
#ifdef F_FULLFSYNC
  // `fsync` leaves it in the disk's own memory on macOS, which a power cut empties. Not every disk knows more.
  do {
    failed = fcntl(fd, F_FULLFSYNC) == -1;
  } while (failed && errno == EINTR);
  // (Any other error is told here: the system may say it only once, and `fsync` then says that all is well.)
  if (!failed || (errno != ENOTSUP && errno != EINVAL && errno != ENOTTY)) {
    return failed ? reason(errno) : 0;
  }
#endif
  do {
    failed = fsync(fd) != 0;
  } while (failed && errno == EINTR);
  // (EINVAL: what this is can't be asked for it, such as a folder on some disks in the network.)
  return failed && errno != EINVAL ? reason(errno) : 0;
}
int32_t vfiles_writer_flush(vfiles_writer *w) { return onto_disk(w->fd); }
int32_t vfiles_writer_close(vfiles_writer *w) {
  // It is closed also when this fails, and after EINTR: never twice.
  const int32_t why = close(w->fd) && errno != EINTR ? reason(errno) : 0;
  free(w);
  return why;
}
int32_t vfiles_rename(const char *from, const char *to) { return rename(from, to) ? refusal(errno) : 0; }
int32_t vfiles_folder_flush(const char *path) {
  const int fd = open(path, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
  if (fd < 0) {
    return reason(errno);
  }
  const int32_t why = onto_disk(fd);
  close(fd);
  return why;
}
