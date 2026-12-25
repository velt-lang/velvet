// A file's bytes from any place in it, on every system. Velt's `readAt` does this on two of three (velt #2755), and its `openRead` ends
// programs that hold certain closures (docs/velt-gaps.md): with both mended this can go.
//
// Reading waits for the disk: not on the thread that draws. Any thread may use a file, one at a time; `vfiles_read` alone by several.
#ifndef VFILES_H
#define VFILES_H

#include <stddef.h>
#include <stdint.h>

typedef struct vfiles_file vfiles_file;

// Why there is no file, or no bytes. NONE: there is none of that name, or it is no plain one: a folder, or a pipe, which would be waited
// for. DENIED: it is there and may not be read. MANY: the program has too many files open. FAILS: anything else.
enum { VFILES_NONE = -1, VFILES_FAILS = -2, VFILES_DENIED = -3, VFILES_MANY = -4 };

// The system's part (native/posix/file.c, native/win/file.c). `path` is UTF-8 and may be as long as the system allows. NULL: it can't be
// opened, and `why`, unless NULL, gets one of the above. Others may write to it, move it and delete it meanwhile.
vfiles_file *vfiles_open(const char *path, int32_t *why);
// How many bytes it has now; -1: it can't be told.
int64_t vfiles_size(vfiles_file *f);
// Reads `count` from byte `at` on: how many there were, fewer only at the end; -1: it fails.
int64_t vfiles_read(vfiles_file *f, int64_t at, uint8_t *into, int64_t count);
void vfiles_close(vfiles_file *f);

// A part of a file, read in one go: what `vfiles_run` opens it closes again.
typedef struct vfiles_job vfiles_job;
// NULL: there is no memory for `count` bytes.
vfiles_job *vfiles_begin(const char *path, int64_t at, int64_t count);
// Reads, once. This is what waits.
void vfiles_run(vfiles_job *job);
// How many bytes there were; below 0: why none could be read.
int64_t vfiles_got(const vfiles_job *job);
// Frees it. `into`, unless NULL, has room for what `vfiles_got` says and gets that.
void vfiles_end(vfiles_job *job, uint8_t *into);

// A file, or a part of one, that is open: for the C of another package, which can't call this one's by name (on Windows each package's is
// a library of its own). It is handed over by value, by Velt. Whoever has it closes it, once; `read` and `size` are as above, and are
// called by one at a time, on any thread. The functions live as long as the program. velvet-sound has the same struct, `vsnd_source`.
typedef struct vfiles_source {
  void *of;
  int64_t (*size)(void *of);
  int64_t (*read)(void *of, int64_t at, uint8_t *into, int64_t count);
  void (*close)(void *of);
} vfiles_source;
_Static_assert(sizeof(vfiles_source) == 4 * sizeof(void *) && offsetof(vfiles_source, of) == 0 &&
                   offsetof(vfiles_source, size) == sizeof(void *) &&
                   offsetof(vfiles_source, read) == 2 * sizeof(void *) &&
                   offsetof(vfiles_source, close) == 3 * sizeof(void *),
               "as velvet-sound has it");
// `length` bytes from byte `from` on, or as many of them as there are, of which nothing else of the file is seen; below 0: all that
// follow, also those that are written later. NULL: as `vfiles_open`.
vfiles_source *vfiles_source_open(const char *path, int64_t from, int64_t length);
// Frees the struct alone, once it was handed over.
void vfiles_source_free(vfiles_source *source);

#endif
