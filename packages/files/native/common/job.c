// A part of a file, read in one go (files.h).
#include "../files.h"

#include <stdlib.h>
#include <string.h>

struct vfiles_job {
  char *path;
  uint8_t *bytes;
  int64_t at, count, got;
};

vfiles_job *vfiles_begin(const char *path, int64_t at, int64_t count) {
  const size_t length = strlen(path) + 1;
  vfiles_job *job = calloc(1, sizeof *job);
  char *own = malloc(length);
  uint8_t *bytes = count >= 0 && (uint64_t)count < SIZE_MAX ? malloc((size_t)count + 1) : NULL;
  if (!job || !own || !bytes) {
    free(job);
    free(own);
    free(bytes);
    return NULL;
  }
  memcpy(own, path, length);
  *job = (vfiles_job){own, bytes, at, count, VFILES_NONE};
  return job;
}
void vfiles_run(vfiles_job *job) {
  int32_t why = VFILES_FAILS;
  vfiles_file *f = vfiles_open(job->path, &why);
  job->got = why;
  if (f) {
    const int64_t got = vfiles_read(f, job->at, job->bytes, job->count);
    job->got = got < 0 ? VFILES_FAILS : got;
    vfiles_close(f);
  }
}
int64_t vfiles_got(const vfiles_job *job) { return job->got; }
void vfiles_end(vfiles_job *job, uint8_t *into) {
  if (into && job->got > 0) {
    memcpy(into, job->bytes, (size_t)job->got);
  }
  free(job->path);
  free(job->bytes);
  free(job);
}
