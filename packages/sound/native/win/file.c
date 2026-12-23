// Files the OS decodes: not yet on Windows (epic E13, task 5: Media Foundation). None opens; WAV files don't
// need it.
#include <stddef.h>

#include "../sound.h"

vsnd_file *vsnd_file_open(const char *path) {
  (void)path;
  return NULL;
}
int32_t vsnd_file_channels(vsnd_file *f) { return (void)f, 0; }
double vsnd_file_rate(vsnd_file *f) { return (void)f, 0; }
int64_t vsnd_file_frames(vsnd_file *f) { return (void)f, 0; }
int64_t vsnd_file_read(vsnd_file *f, float *samples, int64_t frames) {
  return (void)f, (void)samples, (void)frames, -1;
}
int32_t vsnd_file_seek(vsnd_file *f, int64_t frame) { return (void)f, (void)frame, 0; }
void vsnd_file_close(vsnd_file *f) { (void)f; }
