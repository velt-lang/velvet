// What the sound output (output.c) needs of an OS: native/<os>/device.c. The watching over a device, which
// is the same on each, is output.c's: that one goes, that none is there, that one says nothing any more.
//
// The OS's part, whatever the OS's own way:
// - takes 48000 frames a second of 2 floats, and turns them into what the device wants, also when that
//   changes while it plays;
// - calls `vsnd_output_take` on a thread of real-time priority, its own or the OS's, that nothing in the
//   program holds up;
// - plays on the device the user chose. When they choose another it either goes there by itself, or says so
//   by `vsnd_device_gone`, within a second. A device that another program holds alone counts as none;
// - never touches a volume that the system shows or remembers.
#ifndef VSND_DEVICE_H
#define VSND_DEVICE_H

#include "sound.h"

typedef struct vsnd_output vsnd_output;
typedef struct vsnd_device vsnd_device;

// All of these are called on the output's own thread, so they may wait: wireless headphones take seconds.
// Opens the user's device; NULL: there is none, or it fails. It takes nothing yet.
vsnd_device *vsnd_device_open(vsnd_output *o);
// From now on it takes sound. 0: it fails.
int32_t vsnd_device_start(vsnd_device *d);
// Whether another must be opened in its place: it failed, or it isn't the user's any more.
int32_t vsnd_device_gone(vsnd_device *d);
// Seconds from when it takes sound to when that is heard, as it is now; 0: unknown.
double vsnd_device_latency(vsnd_device *d);
// Once this is done it calls no more.
void vsnd_device_close(vsnd_device *d);

// What the device calls (output.c). On its thread of real-time priority: fills `out` with the next frames.
void vsnd_output_take(vsnd_output *o, float *out, int64_t frames);
// On any other: something happened, look at once. Not after `vsnd_device_close`.
void vsnd_output_look(vsnd_output *o);

// Lets another thread go first.
void vsnd_yield(void);
// A thread that nobody waits for. 0: there is none to be had.
int32_t vsnd_thread(void (*run)(void *), void *context);
// Nanoseconds that go on evenly, but not while the machine sleeps.
int64_t vsnd_now(void);
// A bell: who waits goes on when it is rung, also when it was rung before, or after `ms`.
typedef struct vsnd_bell vsnd_bell;
vsnd_bell *vsnd_bell_new(void);
void vsnd_bell_ring(vsnd_bell *b);
void vsnd_bell_wait(vsnd_bell *b, int32_t ms);
void vsnd_bell_free(vsnd_bell *b); // NULL: nothing

#endif
