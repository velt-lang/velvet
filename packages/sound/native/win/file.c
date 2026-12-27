// Other compressed files than FLAC and MP3 on Windows (os_file.h): none are read, and nothing is asked of a
// file that never opened.
#include <stddef.h>

#include "../os_file.h"

vsnd_os_file *vsnd_os_file_open(vsnd_bytes *bytes) { return (void)bytes, NULL; }
int32_t vsnd_os_file_channels(vsnd_os_file *f) { return (void)f, 0; }
double vsnd_os_file_rate(vsnd_os_file *f) { return (void)f, 0; }
int64_t vsnd_os_file_frames(vsnd_os_file *f) { return (void)f, -1; }
int64_t vsnd_os_file_read(vsnd_os_file *f, float *samples, int64_t frames) {
  return (void)f, (void)samples, (void)frames, -1;
}
int32_t vsnd_os_file_seek(vsnd_os_file *f, int64_t frame) { return (void)f, (void)frame, 0; }
void vsnd_os_file_close(vsnd_os_file *f) { (void)f; }
