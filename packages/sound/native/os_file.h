// Compressed files of the kinds that only an OS reads: neither FLAC nor MP3, which native/common/file.c reads
// on every system, nor WAV. Each OS's part (native/<os>/file.c), called by common/file.c alone, and what
// sound.h says of `vsnd_file_…` holds for each of these. An OS that reads none has an `open` that gives NULL.
//
// More than two channels become two by `vsnd_fold`, with the file's own left and right. The silence an encoder
// puts before and after the sound is left out where the file says how much it is: a loop would have a hole.
#ifndef VSND_OS_FILE_H
#define VSND_OS_FILE_H

#include "sound.h"

typedef struct vsnd_os_file vsnd_os_file;

// `bytes` stay the caller's, who closes them after this. An OS that knows a kind by its file's ending alone doesn't know it here.
vsnd_os_file *vsnd_os_file_open(vsnd_bytes *bytes);
int32_t vsnd_os_file_channels(vsnd_os_file *f);
double vsnd_os_file_rate(vsnd_os_file *f);
int64_t vsnd_os_file_frames(vsnd_os_file *f);
int64_t vsnd_os_file_read(vsnd_os_file *f, float *samples, int64_t frames);
int32_t vsnd_os_file_seek(vsnd_os_file *f, int64_t frame);
void vsnd_os_file_close(vsnd_os_file *f);

#endif
