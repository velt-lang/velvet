// The two ways sound goes out on Linux, one file each. Either library is opened at run time: a program starts
// where neither is, and then there is no device. All but the calls of `vsnd_output_…` are on the output's
// thread (device.h, whose functions these are, one for one).
#ifndef VSND_LINUX_H
#define VSND_LINUX_H

#include "../device.h"

typedef struct vsnd_pipewire vsnd_pipewire;
// NULL: the service doesn't run, or it has nothing to play on (it may only be there for video).
vsnd_pipewire *vsnd_pipewire_open(vsnd_output *o);
int32_t vsnd_pipewire_start(vsnd_pipewire *p);
int32_t vsnd_pipewire_gone(vsnd_pipewire *p);
double vsnd_pipewire_latency(vsnd_pipewire *p);
void vsnd_pipewire_close(vsnd_pipewire *p);

typedef struct vsnd_alsa vsnd_alsa;
vsnd_alsa *vsnd_alsa_open(vsnd_output *o);
int32_t vsnd_alsa_start(vsnd_alsa *a);
int32_t vsnd_alsa_gone(vsnd_alsa *a);
double vsnd_alsa_latency(vsnd_alsa *a);
void vsnd_alsa_close(vsnd_alsa *a);

#endif
