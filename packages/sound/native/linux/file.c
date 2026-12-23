// Compressed files on Linux, not yet (epic E14, task 5): none opens.
#include <stddef.h>

#include "../sound.h"

vsnd_file *vsnd_file_open(const char *path) {
  (void)path;
  return NULL;
}
int32_t vsnd_file_channels(vsnd_file *f) { (void)f; return 0; }
double vsnd_file_rate(vsnd_file *f) { (void)f; return 0; }
int64_t vsnd_file_frames(vsnd_file *f) { (void)f; return -1; }
int64_t vsnd_file_read(vsnd_file *f, float *samples, int64_t frames) { (void)f; (void)samples; (void)frames; return -1; }
int32_t vsnd_file_seek(vsnd_file *f, int64_t frame) { (void)f; (void)frame; return 0; }
void vsnd_file_close(vsnd_file *f) { (void)f; }
