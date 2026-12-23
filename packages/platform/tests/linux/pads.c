// platform (internal): native/linux/pads.c with devices made up here, as making real ones takes a right that tests
// don't have. linux.test.velt builds and runs it. A file in a folder stands for each device; `open`, `ioctl` and
// `inotify` are asked as always, and the first two answer for these files. Prints what doesn't hold, and gives 1.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <poll.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

static char folder[64];
static int fake_open(const char *path, int flags, ...);
static int fake_ioctl(int fd, unsigned long what, void *to);
#define open fake_open
#define ioctl fake_ioctl
#define VUI_INPUT_DIR "."
#include "../../native/linux/pads.c"
#undef open
#undef ioctl

// --- The devices.
typedef struct { int code, low, high, now; } fake_axis;
typedef struct {
  const char *file, *name;
  int vendor, shakes, locked;
  int keys[24];
  fake_axis axes[12];
  int ours, theirs, held; // both ends, and a key that is down
  struct ff_effect effect;
} fake;
#define FACE BTN_SOUTH, BTN_EAST, BTN_NORTH, BTN_WEST, BTN_TL, BTN_TR, BTN_SELECT, BTN_START, BTN_MODE, BTN_THUMBL, BTN_THUMBR
#define STICK(x, y) {x, -32768, 32767, 0}, {y, -32768, 32767, 0}
#define BYTES(x, y) {x, 0, 255, 128}, {y, 0, 255, 127}
#define CROSS {ABS_HAT0X, -1, 1, 0}, {ABS_HAT0Y, -1, 1, 0}
static fake fakes[] = {
  {"event0", "a keyboard", 1, 0, 0, {KEY_A, KEY_B}},
  {"event1", "an Xbox pad", 0x045e, 1, 0, {FACE},
   {STICK(ABS_X, ABS_Y), STICK(ABS_RX, ABS_RY), {ABS_Z, 0, 1023, 0}, {ABS_RZ, 0, 1023, 0}, CROSS}},
  {"event2", "Sony's", 0x054c, 0, 0, {FACE, BTN_TL2, BTN_TR2},
   {BYTES(ABS_X, ABS_Y), BYTES(ABS_RX, ABS_RY), {ABS_Z, 0, 255, 0}, {ABS_RZ, 0, 255, 0}, CROSS}},
  {"event3", "Sony's: how it is held", 0x054c, 0, 0, {0}, {STICK(ABS_X, ABS_Y)}},
  {"event4", "Android's", 0x2dc8, 0, 0, {FACE},
   {BYTES(ABS_X, ABS_Y), BYTES(ABS_Z, ABS_RZ), {ABS_BRAKE, 0, 255, 0}, {ABS_GAS, 0, 255, 0}, CROSS}},
  {"event5", "Nintendo's", 0x057e, 1, 0,
   {FACE, BTN_TL2, BTN_TR2, BTN_DPAD_UP, BTN_DPAD_DOWN, BTN_DPAD_LEFT, BTN_DPAD_RIGHT},
   {STICK(ABS_X, ABS_Y), STICK(ABS_RX, ABS_RY)}},
};
enum { KEYBOARD, XBOX, SONY, MOTION, ANDROID, NINTENDO, FAKES };

static fake *of_fd(int fd) {
  for (int i = 0; i < FAKES; i++) if (fakes[i].ours == fd) return &fakes[i];
  abort();
}
static int fake_open(const char *path, int flags, ...) {
  for (int i = 0; i < FAKES; i++) {
    fake *f = &fakes[i];
    if (strcmp(path + 2, f->file)) continue;
    int ends[2];
    // A device that may only be read has no motors to write to.
    if (f->locked == 2 || (f->locked == 1 && (flags & O_ACCMODE) != O_RDONLY)) return errno = EACCES, -1;
    if (socketpair(AF_UNIX, SOCK_STREAM | SOCK_NONBLOCK, 0, ends)) abort();
    // One that was closed had this number before.
    for (int k = 0; k < FAKES; k++) if (fakes[k].ours == ends[0]) fakes[k].ours = 0;
    f->ours = ends[0];
    f->theirs = ends[1];
    return f->ours;
  }
  return errno = ENOENT, -1;
}
static void set(void *bits, int i) { ((unsigned long *)bits)[i / 64] |= 1ul << (i % 64); }
static int fake_ioctl(int fd, unsigned long what, void *to) {
  fake *f = of_fd(fd);
  unsigned nr = _IOC_NR(what), size = _IOC_SIZE(what);
  if (what == EVIOCSFF) {
    struct ff_effect *e = to;
    if (e->id < 0) e->id = 3;
    f->effect = *e;
  } else if (what == EVIOCGID) {
    ((struct input_id *)to)->vendor = (uint16_t)f->vendor;
  } else if (nr == _IOC_NR(EVIOCGNAME(0))) {
    snprintf(to, size, "%s", f->name);
  } else if (nr == _IOC_NR(EVIOCGKEY(0))) {
    if (f->held) set(to, f->held);
  } else if (nr == 0x20 + EV_KEY) {
    for (int i = 0; i < 24 && f->keys[i]; i++) set(to, f->keys[i]);
  } else if (nr == 0x20 + EV_FF) {
    if (f->shakes) set(to, FF_RUMBLE);
  } else {
    for (int i = 0; i < 12 && f->axes[i].high; i++) {
      const fake_axis *a = &f->axes[i];
      if (nr == 0x20 + EV_ABS) set(to, a->code);
      else if (nr == 0x40u + (unsigned)a->code)
        *(struct input_absinfo *)to = (struct input_absinfo){.value = a->now, .minimum = a->low, .maximum = a->high};
    }
  }
  return 0;
}
static void make(int i) { close(creat(fakes[i].file, 0600)); }
static void say(int i, int type, int code, int value) {
  struct input_event e = {.type = (uint16_t)type, .code = (uint16_t)code, .value = value};
  if (write(fakes[i].theirs, &e, sizeof e) != sizeof e) abort();
}

// --- What pads.c tells, written down.
static char told[4096];
static int here[VUI_PADS], room = VUI_PADS;
static void note(const char *how, ...) {
  va_list a;
  va_start(a, how);
  vsnprintf(told + strlen(told), sizeof told - strlen(told), how, a);
  va_end(a);
}
int32_t vui_told_pad(const char *name) {
  for (int i = 0; i < room; i++) {
    if (here[i]) continue;
    here[i] = 1;
    note("%d is %s; ", i, name);
    return i;
  }
  return -1;
}
// The state it is asked for at first is mostly rest: only what isn't is written, unless `rest`.
static int rest;
void vui_told_pad_part(int32_t pad, int32_t which, double value, int32_t down) {
  if (rest || value != 0 || down) note("%d:%d %.2f%s; ", pad, which, value, down ? " down" : "");
}
void vui_told_pad_gone(int32_t pad) {
  here[pad] = 0;
  note("%d gone; ", pad);
}

static int wrong;
// Waits until something is there to read, as the loop does; `soon` 0: nothing is expected.
static void expect_told(int line, int soon, const char *what) {
  struct pollfd p = {.fd = vui_pads_fd(), .events = POLLIN};
  if (soon && poll(&p, 1, 5000) != 1) note("nothing came");
  vui_pads_read();
  if (strcmp(told, what)) {
    printf("line %d: told  %s\n          not  %s\n", line, told, what);
    wrong = 1;
  }
  told[0] = 0;
}
#define TOLD(what) expect_told(__LINE__, 1, what)
#define TOLD_ALREADY(what) expect_told(__LINE__, 0, what)
#define HOLDS(what) ((what) ? (void)0 : (void)(wrong = 1, printf("line %d: not %s\n", __LINE__, #what)))

int main(void) {
  snprintf(folder, sizeof folder, "/tmp/velvet-pads-XXXXXX");
  if (!mkdtemp(folder) || chdir(folder)) return 2;

  // Those that are there at the start, with what is held already. A keyboard and a pad's motion are no pads.
  make(KEYBOARD);
  make(XBOX);
  make(MOTION);
  fakes[XBOX].held = BTN_SOUTH;
  fakes[XBOX].axes[4].now = 1023;
  vui_os_pads_start();
  TOLD_ALREADY("0 is an Xbox pad; 0:0 1.00 down; 0:6 1.00 down; ");

  // Each button of an Xbox pad in the order of FACE: X (the kernel's "north") is the left one.
  static const int order[] = {FACE};
  for (int i = 0; i < 11; i++) say(XBOX, EV_KEY, order[i], 1);
  say(XBOX, EV_KEY, KEY_RECORD, 1);
  say(XBOX, EV_KEY, BTN_SOUTH, 2);
  TOLD("0:0 1.00 down; 0:1 1.00 down; 0:2 1.00 down; 0:3 1.00 down; 0:4 1.00 down; 0:5 1.00 down; 0:8 1.00 down; "
       "0:9 1.00 down; 0:16 1.00 down; 0:10 1.00 down; 0:11 1.00 down; ");
  rest = 1;
  say(XBOX, EV_KEY, BTN_SOUTH, 0);
  say(XBOX, EV_ABS, ABS_X, -32768);
  say(XBOX, EV_ABS, ABS_Y, 32767);
  say(XBOX, EV_ABS, ABS_RX, 16384);
  say(XBOX, EV_ABS, ABS_RY, 100);
  say(XBOX, EV_ABS, ABS_Z, 100);
  say(XBOX, EV_ABS, ABS_RZ, 512);
  say(XBOX, EV_ABS, ABS_HAT0X, -1);
  say(XBOX, EV_ABS, ABS_HAT0Y, 1);
  say(XBOX, EV_ABS, ABS_MISC, 7);
  TOLD("0:0 0.00; 0:17 -1.00; 0:18 1.00; 0:19 0.50; 0:20 0.00; 0:6 0.10; 0:7 0.50 down; "
       "0:14 1.00 down; 0:15 0.00; 0:12 0.00; 0:13 1.00 down; ");
  rest = 0;

  // One that comes later is root's at first.
  fakes[SONY].locked = 2;
  make(SONY);
  TOLD("");
  fakes[SONY].locked = 1;
  chmod(fakes[SONY].file, 0640);
  TOLD("1 is Sony's; ");
  // Its buttons are where the kernel says, and a trigger is told of once. A stick's rest is 127 or 128.
  rest = 1;
  say(SONY, EV_KEY, BTN_NORTH, 1);
  say(SONY, EV_KEY, BTN_WEST, 1);
  say(SONY, EV_KEY, BTN_TL2, 1);
  say(SONY, EV_ABS, ABS_Z, 255);
  say(SONY, EV_ABS, ABS_X, 127);
  say(SONY, EV_ABS, ABS_X, 128);
  TOLD("1:3 1.00 down; 1:2 1.00 down; 1:6 1.00 down; 1:17 0.00; 1:17 0.00; ");
  rest = 0;

  // The right stick and the triggers of a pad made for Android; the buttons for a cross and triggers of Nintendo's.
  make(ANDROID);
  TOLD("2 is Android's; ");
  say(ANDROID, EV_ABS, ABS_Z, 255);
  say(ANDROID, EV_ABS, ABS_RZ, 0);
  say(ANDROID, EV_ABS, ABS_BRAKE, 255);
  say(ANDROID, EV_ABS, ABS_GAS, 51);
  TOLD("2:19 1.00; 2:20 -1.00; 2:6 1.00 down; 2:7 0.20 down; ");
  room = 3;
  make(NINTENDO);
  TOLD(""); // no place for it
  unlink(fakes[ANDROID].file);
  close(fakes[ANDROID].theirs);
  TOLD("2 gone; 2 is Nintendo's; ");
  say(NINTENDO, EV_KEY, BTN_TL2, 1);
  say(NINTENDO, EV_KEY, BTN_TR2, 1);
  for (int i = 0; i < 4; i++) say(NINTENDO, EV_KEY, BTN_DPAD_UP + i, 1);
  TOLD("2:6 1.00 down; 2:7 1.00 down; 2:12 1.00 down; 2:13 1.00 down; 2:14 1.00 down; 2:15 1.00 down; ");

  // The kernel lost events: what came between is half a story, and the state is asked for.
  fakes[NINTENDO].held = BTN_EAST;
  fakes[NINTENDO].axes[0].now = 32767;
  say(NINTENDO, EV_SYN, SYN_DROPPED, 0);
  say(NINTENDO, EV_KEY, BTN_START, 1);
  say(NINTENDO, EV_SYN, SYN_REPORT, 0);
  say(NINTENDO, EV_KEY, BTN_SELECT, 1);
  TOLD("2:1 1.00 down; 2:17 1.00; 2:8 1.00 down; ");

  // The motors: given to the pad once, then changed; none here is no fault.
  struct input_event got;
  HOLDS(vui_os_pad_rumble(2, 0, 0, 0) == 1 && read(fakes[NINTENDO].theirs, &got, sizeof got) < 0);
  HOLDS(vui_os_pad_rumble(2, 1, 0.5, 0.25) == 1);
  HOLDS(read(fakes[NINTENDO].theirs, &got, sizeof got) == sizeof got);
  HOLDS(got.type == EV_FF && got.code == 3 && got.value == 1);
  const struct ff_effect *e = &fakes[NINTENDO].effect;
  HOLDS(e->u.rumble.strong_magnitude == 0xffff && e->u.rumble.weak_magnitude == 0x7fff && e->replay.length == 250);
  HOLDS(vui_os_pad_rumble(2, 2, 0, 1000) == 1 && e->replay.length == 0x7fff && e->id == 3);
  HOLDS(read(fakes[NINTENDO].theirs, &got, sizeof got) == sizeof got);
  HOLDS(vui_os_pad_rumble(2, 0, 0, 1) == 1);
  HOLDS(read(fakes[NINTENDO].theirs, &got, sizeof got) == sizeof got && got.value == 0);
  HOLDS(vui_os_pad_rumble(1, 1, 1, 1) == 0 && vui_os_pad_rumble(5, 1, 1, 1) == 0);

  // Stopped, and started again.
  vui_os_pads_stop();
  HOLDS(vui_pads_fd() == -1);
  memset(here, 0, sizeof here);
  fakes[XBOX].held = 0;
  fakes[XBOX].axes[4].now = 0;
  unlink(fakes[NINTENDO].file);
  unlink(fakes[SONY].file);
  vui_os_pads_start();
  TOLD_ALREADY("0 is an Xbox pad; ");
  vui_os_pads_stop();

  for (int i = 0; i < FAKES; i++) unlink(fakes[i].file);
  if (chdir("/")) return 2;
  rmdir(folder);
  return wrong;
}
