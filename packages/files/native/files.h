// A file's bytes from any place in it, and a file that is written, on every system. Velt's `readAt` does the first on two of three
// (velt #2755, docs/velt-gaps.md): with the third this can go.
//
// Reading waits for the disk: not on the thread that draws. Any thread may use a file, one at a time; `vfiles_read` alone by several.
#ifndef VFILES_H
#define VFILES_H

#include <stddef.h>
#include <stdint.h>

typedef struct vfiles_file vfiles_file;

// Why there is no file, or no bytes. NONE: there is none of that name, or it is no plain one: a folder, or a pipe, which would be waited
// for. DENIED: it is there and may not be read. MANY: the program has too many files
// open. FULL: there is no room on the disk. FAILS: anything else.
enum { VFILES_NONE = -1, VFILES_FAILS = -2, VFILES_DENIED = -3, VFILES_MANY = -4, VFILES_FULL = -5 };

// The system's part (native/posix/file.c, native/win/file.c). `path` is UTF-8 and may be as long as the system allows. NULL: it can't be
// opened, and `why`, unless NULL, gets one of the above. Others may write to it, move it and delete it meanwhile.
vfiles_file *vfiles_open(const char *path, int32_t *why);
// How many bytes it has now; -1: it can't be told.
int64_t vfiles_size(vfiles_file *f);
// Reads `count` from byte `at` on: how many there were, fewer only at the end; -1: it fails.
int64_t vfiles_read(vfiles_file *f, int64_t at, uint8_t *into, int64_t count);
void vfiles_close(vfiles_file *f);

// A file that is written from its beginning, one part after the other. By one thread at a time; it waits for the disk, not for the thread
// that draws. (Velt's calls for this aren't there on Windows: velt #2755.)
typedef struct vfiles_writer vfiles_writer;
// Begins the file `path` anew: what was in it is gone. Others may read it meanwhile. NULL: it can't be, and `why`, unless NULL, gets one
// of the above. NONE: its folder isn't there. DENIED: also where a folder or a pipe has the name, or another program has the file for the
// moment.
vfiles_writer *vfiles_writer_open(const char *path, int32_t *why);
// How many of the `count` bytes it took: it may be fewer, and then the rest is given again. Below 0: why it took none.
int64_t vfiles_writer_write(vfiles_writer *w, const uint8_t *bytes, int64_t count);
// All that was written is on the disk when this returns 0; below 0: why not.
int32_t vfiles_writer_flush(vfiles_writer *w);
// Closes and frees it, in any case. 0, or why the system wasn't content.
int32_t vfiles_writer_close(vfiles_writer *w);

// Gives the file `from` the name `to`, in place of a file that has it: who opens `to` finds the one or the other, whole. 0, or why not,
// and then both are as they were. DENIED: also where another program holds one of them for the moment.
int32_t vfiles_rename(const char *from, const char *to);
// The names in a folder are on the disk when this returns 0. Windows can't be asked for it and gets 0: there `vfiles_rename` itself waits
// for it.
int32_t vfiles_folder_flush(const char *path);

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

// Android alone (native/android/packed.c): the file that is the app's package, in which its own files lie; "": nobody said. The system's
// side of the app says it by `vfiles_packed_in`, once, before the app begins.
const char *vfiles_packed(void);
void vfiles_packed_in(const char *path);

// A file, or a part of one, that is open: for the C of another package, which can't call this one's by name (on Windows each package's is
// a library of its own). It is handed over by value, by Velt. Whoever has it closes it, once; `read` and `size` are as above, and are
// called by one at a time, on any thread. The functions live as long as the program. velvet/sound has the same struct, `vsnd_source`.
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
               "as velvet/sound has it");
// `length` bytes from byte `from` on, or as many of them as there are, of which nothing else of the file is seen; below 0: all that
// follow, also those that are written later. NULL: as `vfiles_open`.
vfiles_source *vfiles_source_open(const char *path, int64_t from, int64_t length);
// Frees the struct alone, once it was handed over.
void vfiles_source_free(vfiles_source *source);

#endif
