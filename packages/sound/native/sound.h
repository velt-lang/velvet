// The sound library's C API: a mixer and its output, the same on every OS (control.c, mix.c, output.c), and
// what each OS has of its own: the device (device.h), and those
// compressed files that only it reads (os_file.h).
//
// Two sides use a mixer at once. The audio thread calls `vsnd_mix_out` or `vsnd_mix_live`, which are in
// mix.c with all they call, and nothing else. Everything else is the game's side, on any thread.
#ifndef VSND_H
#define VSND_H

#include <stddef.h>
#include <stdint.h>

typedef struct vsnd_data vsnd_data;
typedef struct vsnd_stream vsnd_stream;
typedef struct vsnd_mixer vsnd_mixer;
typedef struct vsnd_bytes vsnd_bytes;
typedef struct vsnd_file vsnd_file;
typedef struct vsnd_lower vsnd_lower;

// Samples are 32-bit floats, 1 or 2 channels by turns. A mixer gives 2 at 48000 a second, and mixes 128
// at a time: a change is heard with the next such block but one.
enum { VSND_RATE = 48000, VSND_BLOCK = 128, VSND_GROUPS = 16 };

// A whole sound: a copy of the samples, in which what is no number is silence, and what is beyond all
// measure as loud as a million. NULL: out of memory. Voices
// that play it keep it: it goes when it was freed and the last of them is over, a tenth of a second later at
// most while a device plays.
vsnd_data *vsnd_data_new(const float *samples, int64_t frames, int32_t channels, double rate);
void vsnd_data_free(vsnd_data *d);

// A sound that is written while it plays, a second or more ahead, by one thread. It holds at least 16384
// frames: a writer that waits for room for 8192 never waits for ever.
vsnd_stream *vsnd_stream_new(int32_t channels, double rate);
// How many frames fit now; -1 once the voice that played it is over: nobody will read more.
int64_t vsnd_stream_room(vsnd_stream *s);
void vsnd_stream_write(vsnd_stream *s, const float *samples, int64_t frames);
// What was written is all there is.
void vsnd_stream_end(vsnd_stream *s);
void vsnd_stream_free(vsnd_stream *s);

// Tests: how many sounds and streams hold memory now.
int32_t vsnd_test_living(void);

vsnd_mixer *vsnd_mixer_new(int32_t voices);
// No other thread may use it any more. Closes its output first.
void vsnd_mixer_free(vsnd_mixer *m);
// Mixes the next `frames` into `out`, for the game's side.
void vsnd_mix(vsnd_mixer *m, float *out, int64_t frames);
// The same for the audio thread. Never waits: gives 0, and silence, while another thread mixes, or when
// another output has the turn.
int32_t vsnd_mix_live(vsnd_mixer *m, int32_t turn, float *out, int64_t frames);
// The same for a device: what it gets begins and ends without a click, also when the mix does so in the
// middle of a wave (the turn is over). `seam` is what it keeps of it from call to call, zeros for a device
// just opened. 0: it is silence, and stays so until the turn's mix comes back.
enum { VSND_SEAM = 6 };
int32_t vsnd_mix_out(vsnd_mixer *m, int32_t turn, float seam[VSND_SEAM], float *out, int64_t frames);
// How many frames were given out so far.
int64_t vsnd_time(vsnd_mixer *m);
// The last `frames` given out, both channels, but for the newest `back`: whole and in order, whoever mixes
// meanwhile. Before the first, and since an output was stopped, there is silence. The mixer keeps
// VSND_KEPT frames, and `back` goes no further than that allows. Never holds the audio thread up.
enum { VSND_KEPT = 16384, VSND_KEPT_MOST = 8192 };
void vsnd_recent(vsnd_mixer *m, float *out, int64_t frames, int64_t back);
int32_t vsnd_playing(vsnd_mixer *m);
// How often a stream had not enough written.
int64_t vsnd_starved(vsnd_mixer *m);

typedef struct vsnd_how {
  double volume, pitch, pan;
  // Its place, `placed` != 0; as loud as recorded up to `full` away, silent from `gone` on. (Not near and
  // far: Windows' headers make those words nothing.)
  double x, y, z, full, gone;
  // Loops from frame `loop_from` up to `loop_to` (0: no loop); begins at frame `from`.
  int64_t from, loop_from, loop_to;
  // The frame of the mixer's time its first sample is given out at (past: at once).
  int64_t at;
  // Seconds it takes to come up.
  double fade;
  int32_t placed, group, paused;
} vsnd_how;
// Plays `d`, or else `s` (one of them is NULL). Gives the voice, 0 when all are taken.
int64_t vsnd_play(vsnd_mixer *m, vsnd_data *d, vsnd_stream *s, const vsnd_how *how);

// A voice that is over takes all of these and does nothing.
int32_t vsnd_voice_playing(vsnd_mixer *m, int64_t voice);
// The frame of the sound it is at, as last mixed (a stream's: counted on over its loops); -1: it is over.
int64_t vsnd_voice_at(vsnd_mixer *m, int64_t voice);
// Goes to `volume` in `seconds`. `from` >= 0: from there on; what sounds now goes there first, in a moment.
// Of two such orders between two blocks only the last counts.
void vsnd_voice_volume(vsnd_mixer *m, int64_t voice, double volume, double seconds, double from);
void vsnd_voice_pitch(vsnd_mixer *m, int64_t voice, double pitch);
void vsnd_voice_pan(vsnd_mixer *m, int64_t voice, double pan);
void vsnd_voice_place(vsnd_mixer *m, int64_t voice, double x, double y, double z);
void vsnd_voice_pause(vsnd_mixer *m, int64_t voice, int32_t paused);
// Ends it, in `seconds`: at once when nothing of it is heard. One that is paused on its way out stands
// still as any other.
void vsnd_voice_stop(vsnd_mixer *m, int64_t voice, double seconds);

// Group 0 to VSND_GROUPS - 1; -1: all.
void vsnd_group_volume(vsnd_mixer *m, int32_t group, double volume, double seconds, double from);
void vsnd_group_pause(vsnd_mixer *m, int32_t group, int32_t paused);
// Where the listener is and looks, and what is to the right: both 1 long.
void vsnd_listener(vsnd_mixer *m, double x, double y, double z, double ahead_x, double ahead_y,
                   double ahead_z, double right_x, double right_y, double right_z);

// The rule for more than two channels, of every kind of file on every system: left and right stay what they
// are, and each other channel is heard in the middle, half as loud. `left` and `right`: which of a frame's
// are those (a decoder may give the centre first). `to` may be `from`. One or two channels stay as they are.
void vsnd_fold(const float *from, int32_t channels, int32_t left, int32_t right, int64_t frames, float *to);
// Samples as a WAV file has them, as floats, with the first two channels left and right, at most
// VSND_CHANNELS. `kind`: VSND_U8 and so on, low byte first.
enum { VSND_U8, VSND_S16, VSND_S24, VSND_S32, VSND_F32, VSND_F64, VSND_CHANNELS = 32 };
void vsnd_unpack(const uint8_t *bytes, int32_t kind, int32_t channels, int64_t frames, float *samples);

// Brings 1 or 2 channels of more than 48000 samples a second down to 48000, piece by piece, without what
// can't be heard at that rate. NULL: out of memory.
vsnd_lower *vsnd_lower_new(int32_t channels, double rate);
void vsnd_lower_free(vsnd_lower *l);
// The next frame taken is this one: gives the frame of the file to give from on.
int64_t vsnd_lower_seek(vsnd_lower *l, int64_t frame);
// The next frames, at most VSND_LOWER_MOST; none: that is the file's end. Only when `take` gave 0.
enum { VSND_LOWER_MOST = 8192 };
void vsnd_lower_give(vsnd_lower *l, const float *samples, int64_t frames);
// Up to `frames` new ones: how many; 0: it needs more of the file, -1: that was the end.
int64_t vsnd_lower_take(vsnd_lower *l, float *to, int64_t frames);

// Plays the mixer on the device the user chose, whichever that is at the time (within a second or so of the
// choice), until `vsnd_stop_output` or `vsnd_mixer_free`. While there is none, or it fails, the mixer's time
// goes on unheard. `how`: VSND_SILENT mixes, but the device gets zeros, and no volume is touched;
// VSND_PRETENDED is for tests, on machines without a device: a thread that takes the sound as one would.
// `opening`: tests, seconds that a device takes to open.
enum { VSND_AUDIBLE, VSND_SILENT, VSND_PRETENDED };
void vsnd_start_output(vsnd_mixer *m, int32_t how, double opening);
// Once this returns no device mixes: the one that did goes down from its last sample to silence, and closes
// by and by.
void vsnd_stop_output(vsnd_mixer *m);
// Whether a device takes the sound now.
int32_t vsnd_heard(vsnd_mixer *m);
// How many seconds after `vsnd_time` the device lets that be heard: 0.01 to 0.05 as a rule, 0.1 to 0.2 with
// wireless headphones; 0: unknown, or no device.
double vsnd_latency(vsnd_mixer *m);
// For the system's side of an app, never the app: a phone's host, or this library's own part for a system that tells it there. A
// host that is built without this library has none of these words: it names them as weak ones, where its linker takes that, and an
// app without sound links and runs.
//
// The system wants silence for the reason `why`, or no more (`on` 0). While any reason holds, no output of this process has a
// device and no mixer's time that a device drives goes on, so a sound goes on where it was; when the last is gone a device is
// opened anew and comes up from silence. On any thread; nothing of the wave is given out from the device's next call on, and the
// device is closed within two tenths of a second.
enum {
  VSND_REST_BEHIND = 1, // the app is behind another
  VSND_REST_OTHER = 2, // a call, or another app that the system gave the sound to
  // Headphones were pulled out. Over at the person's next touch or key in the app, or when the app comes to the front again: on
  // every system the same, as the going on is the person's.
  VSND_REST_LOUD = 4,
};
// A reason said twice is said once, and taking one off that isn't on does nothing: so a host may take a reason off whenever it
// knows that it is over, also where the system never said so (a call that the person left for another app). `on` 0 is the host's
// promise that a device can be opened: where the system still refuses that, the host leaves the reason on and tries at its next word.
void vsnd_rest(int32_t why, int32_t on);
// Whether the app has an output, at rest or not: only then is the system asked for the sound, so that an app that plays
// nothing never stops the person's music. `tell` is called when that changes, on any thread, and at once when it is 1 already;
// it asks `vsnd_wanted` at its own time. NULL: nobody.
int32_t vsnd_wanted(void);
void vsnd_wanted_by(void (*tell)(void));
// Tests: how often that was told; the first call begins to count.
int32_t vsnd_test_told(void);
// Tests: the device stops without a word, and the next `refusals` tries to open one fail. Each one opened
// then takes nothing for the first `deaf` tenths of a second, as headphones that wake up.
void vsnd_test_break(vsnd_mixer *m, int32_t refusals, int32_t deaf);
// Tests: how many pretended devices were closed in the middle of a wave.
int32_t vsnd_test_cuts(void);
// Tests: how many pretended devices are open now.
int32_t vsnd_test_devices(void);

// Something open that has bytes: a file, or a part of one. velvet/files opens it (`vfiles_source` in its files.h is the same struct) and
// hands it in by value: from the call on, what is here owns `of` and closes it, once, also when it has no use for it. `size`: how many
// there are now; -1: it can't be told. `read`: as many as there are of `count` from byte `at` on, fewer only at the end; -1: it fails.
// It is called by one at a time, and on another thread than the one that opened it. The functions live as long as the program.
typedef struct vsnd_source {
  void *of;
  int64_t (*size)(void *of);
  int64_t (*read)(void *of, int64_t at, uint8_t *into, int64_t count);
  void (*close)(void *of);
} vsnd_source;
_Static_assert(sizeof(vsnd_source) == 4 * sizeof(void *) && offsetof(vsnd_source, of) == 0 &&
                   offsetof(vsnd_source, size) == sizeof(void *) && offsetof(vsnd_source, read) == 2 * sizeof(void *) &&
                   offsetof(vsnd_source, close) == 3 * sizeof(void *),
               "as velvet/files has it");

// A source for Velt, which reads WAV files itself (native/common/bytes.c). NULL: out of memory; the source is closed then.
vsnd_bytes *vsnd_bytes_open(const vsnd_source *from);
int64_t vsnd_bytes_size(vsnd_bytes *b);
int64_t vsnd_bytes_read(vsnd_bytes *b, int64_t at, uint8_t *into, int64_t count);
void vsnd_bytes_close(vsnd_bytes *b);

// Compressed files (native/common/file.c), as floats at their own rate, on any thread, each file on one at a
// time. FLAC and MP3 are read by our own decoders on every system: a game that has them sounds the same
// everywhere. Whatever else the OS reads (os_file.h: AAC and more on a Mac) is welcome, and no app may count on
// it. WAV never comes here. More than two channels become two by `vsnd_fold`; what an encoder put before and
// after the sound is left out.
// NULL: it can't be read; the source is closed then, too.
vsnd_file *vsnd_file_open(const vsnd_source *from);
int32_t vsnd_file_channels(vsnd_file *f); // 1 or 2, as read
double vsnd_file_rate(vsnd_file *f);
// How many frames it has, maybe only a guess; -1: unknown.
int64_t vsnd_file_frames(vsnd_file *f);
// Reads the next frames, as many as there are at once: 0: its end, -1: it is broken.
int64_t vsnd_file_read(vsnd_file *f, float *samples, int64_t frames);
// The next frame read is this one, exactly. 0: that can't be done, also when it lies beyond the end; what is
// read then is anybody's guess.
int32_t vsnd_file_seek(vsnd_file *f, int64_t frame);
void vsnd_file_close(vsnd_file *f);

#endif
