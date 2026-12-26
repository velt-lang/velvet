// Files that are kept whole, and the lock for who writes them. On any thread: nothing here is shared between calls.
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../vui.h"

// The lock is the open file's: `flock` goes by that, so it also holds between two of this program, and the kernel lets it go
// when the program ends in any way. A program that this one starts doesn't get it (CLOEXEC).
struct vui_guard {
  int file;
};
vui_guard *vui_file_lock(const char *path, int32_t *error) {
  *error = 0;
  int f;
  while ((f = open(path, O_RDWR | O_CREAT | O_CLOEXEC, 0666)) < 0 && errno == EINTR) {}
  if (f < 0) {
    *error = errno;
    return NULL;
  }
  if (flock(f, LOCK_EX | LOCK_NB)) {
    *error = errno == EWOULDBLOCK ? 0 : errno;
    close(f);
    return NULL;
  }
  vui_guard *g = malloc(sizeof *g);
  g->file = f;
  return g;
}
void vui_file_unlock(vui_guard *g) {
  close(g->file);
  free(g);
}

// `fsync` leaves it in the disk's own memory here, which a power cut empties. Not every disk can do more (one in the network).
static int onto_disk(int f) { return fcntl(f, F_FULLFSYNC) == -1 && fsync(f) ? errno : 0; }
static int fill(int f, const char *data, uint64_t size) {
  while (size) {
    // (One of more than 2 GB is refused whole.)
    ssize_t n = write(f, data, size < 1 << 30 ? size : 1 << 30);
    if (n < 0 && errno == EINTR) continue;
    if (n < 0) return errno;
    data += n;
    size -= (uint64_t)n;
  }
  // On the disk before it has the name: after a power cut there is the old file or the new one.
  return onto_disk(f);
}
// A new file in the same folder. What has a name there already is somebody's: it stays, and the next name is tried.
static int make_beside(const char *path, char **name) {
  const char *end = strrchr(path, '/');
  int folder = end ? (int)(end - path) + 1 : 0, f = -1, error = EEXIST;
  for (int n = 0; f < 0 && error == EEXIST && n < 10000; n++) {
    if (asprintf(name, "%.*s.velvet-%ld-%d.new", folder, path, (long)getpid(), n) < 0) return errno = ENOMEM, -1;
    while ((f = open(*name, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0666)) < 0 && errno == EINTR) {}
    if (f < 0) error = errno, free(*name);
  }
  if (f < 0) errno = error;
  return f;
}
int32_t vui_file_replace(const char *path, const void *data, uint64_t size) {
  char *beside;
  struct stat was;
  int there = !lstat(path, &was) && S_ISREG(was.st_mode), error = 0;
  int f = make_beside(path, &beside);
  if (f < 0) return errno;
  // Who may read it stays as its user has set it.
  if (there && fchmod(f, was.st_mode & 07777)) error = errno;
  if (!error) error = fill(f, data, size);
  if (close(f) && !error) error = errno;
  if (!error && rename(beside, path)) error = errno;
  if (error) unlink(beside);
  free(beside);
  if (error) return error;
  // The new name on the disk as well. It has its place already, so nothing that goes wrong here is a failure.
  char *folder = strdup(path), *end = strrchr(folder, '/');
  if (end) {
    end[end == folder] = 0;
    f = open(folder, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (f >= 0) onto_disk(f), close(f);
  }
  free(folder);
  return 0;
}

void vui_file_error(int32_t error, char *text, int32_t size) {
  char said[256];
  strerror_r(error, said, sizeof said); // (says so itself when it doesn't know the number)
  snprintf(text, (size_t)size, "%s (%d)", said, error);
}
