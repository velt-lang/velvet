// Gamepads, by evdev: /dev/input/event*, as the kernel's Documentation/input/gamepad.rst lays them out. A device is a
// gamepad when it has the lowest of the four buttons and a stick. Joysticks from before that layout number their
// buttons as they like; without a table of them all nobody can say which is which, so they aren't reported.
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/inotify.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "linux.h"

#ifndef VUI_INPUT_DIR // tests/linux/pads.c has one of its own
#define VUI_INPUT_DIR "/dev/input"
#endif

enum { AXES = ABS_HAT3Y + 1, NONE = -1, SOUTH = 0, EAST, WEST, NORTH, LB, RB, LT, RT, BACK, START, LS, RS, UP, DOWN,
       LEFT, RIGHT, HOME, LX, LY, RX, RY };
typedef struct {
  int fd;
  char file[32];                 // its name in the directory; empty: nobody is here
  int by_place;                  // see `button_of`
  int16_t axis[AXES];            // the part an axis moves, or NONE
  struct input_absinfo abs[AXES];
  int dropped;                   // the kernel lost events: the state is asked for at the next report
  struct ff_effect shake;        // id -1: not given to the pad yet
  int shakes;
} device;
// By the place that common/pads.c gave.
static device devices[VUI_PADS];
// `all` waits for the pads and for `watch`, which tells what comes into the directory.
static int all = -1, watch = -1;

#define BITS(n) (((n) + 8 * sizeof(long) - 1) / (8 * sizeof(long)))
static int has(const unsigned long *bits, int i) {
  return (int)(bits[(size_t)i / (8 * sizeof(long))] >> ((size_t)i % (8 * sizeof(long))) & 1);
}

static int button_of(const device *d, int code) {
  switch (code) {
    case BTN_SOUTH: return SOUTH;
    case BTN_EAST: return EAST;
    // The kernel's names say where a button is, and its drivers for Sony's and Nintendo's pads mean that. All others
    // mean the letter the code had before: X and Y as on an Xbox pad, where X is the left one.
    case BTN_NORTH: return d->by_place ? NORTH : WEST;
    case BTN_WEST: return d->by_place ? WEST : NORTH;
    case BTN_TL: return LB;
    case BTN_TR: return RB;
    case BTN_TL2: return LT;
    case BTN_TR2: return RT;
    case BTN_SELECT: return BACK;
    case BTN_START: return START;
    case BTN_MODE: return HOME;
    case BTN_THUMBL: return LS;
    case BTN_THUMBR: return RS;
    case BTN_DPAD_UP: return UP;
    case BTN_DPAD_DOWN: return DOWN;
    case BTN_DPAD_LEFT: return LEFT;
    case BTN_DPAD_RIGHT: return RIGHT;
    default: return NONE;
  }
}
static int moved_by_axis(const device *d, int part) {
  for (int i = 0; i < AXES; i++) if (d->axis[i] == part) return 1;
  return 0;
}
static void key(int32_t pad, int code, int down) {
  int part = button_of(&devices[pad], code);
  // Some triggers are a button and an axis: the axis says more.
  if (part == NONE || ((part == LT || part == RT) && moved_by_axis(&devices[pad], part))) return;
  vui_told_pad_part(pad, part, down, down);
}
static void axis(int32_t pad, int code, int value) {
  device *d = &devices[pad];
  if (code >= AXES || d->axis[code] == NONE) return;
  int part = d->axis[code];
  if (part == LEFT || part == UP) { // the cross: -1, 0 or 1
    vui_told_pad_part(pad, part, value < 0, value < 0);
    vui_told_pad_part(pad, part + (part == LEFT ? RIGHT - LEFT : DOWN - UP), value > 0, value > 0);
    return;
  }
  double low = d->abs[code].minimum, high = d->abs[code].maximum;
  double v = fmin(fmax((value - low) / (high - low), 0), 1);
  if (part == LT || part == RT) {
    vui_told_pad_part(pad, part, v, v > 0.12); // a finger that only rests on it presses nothing
    return;
  }
  v = 2 * v - 1;
  // 0 to 255 has no middle: at rest it is 127 or 128.
  vui_told_pad_part(pad, part, fabs(v) < 0.01 ? 0 : v, 0);
}
static void ask_all(int32_t pad) {
  device *d = &devices[pad];
  unsigned long down[BITS(KEY_CNT)] = {0};
  if (ioctl(d->fd, EVIOCGKEY(sizeof down), down) >= 0) {
    for (int i = BTN_GAMEPAD; i <= BTN_DPAD_RIGHT; i++) if (button_of(d, i) != NONE) key(pad, i, has(down, i));
  }
  for (int i = 0; i < AXES; i++) {
    struct input_absinfo now;
    if (d->axis[i] != NONE && ioctl(d->fd, EVIOCGABS(i), &now) >= 0) axis(pad, i, now.value);
  }
}

static void lay_out(device *d, const unsigned long *axes) {
  for (int i = 0; i < AXES; i++) {
    d->axis[i] = NONE;
    if (has(axes, i) && (ioctl(d->fd, EVIOCGABS(i), &d->abs[i]) < 0 || d->abs[i].maximum <= d->abs[i].minimum))
      d->abs[i] = (struct input_absinfo){.minimum = -1, .maximum = 1};
  }
#define PAIR(a, b, first, second) (has(axes, a) && has(axes, b) ? (d->axis[a] = first, d->axis[b] = second, 1) : 0)
  PAIR(ABS_X, ABS_Y, LX, LY);
  PAIR(ABS_HAT0X, ABS_HAT0Y, LEFT, UP);
  // Pads made for Android have the right stick on Z and RZ, where others have the triggers.
  int z_free = PAIR(ABS_RX, ABS_RY, RX, RY) || !PAIR(ABS_Z, ABS_RZ, RX, RY);
  if (!PAIR(ABS_BRAKE, ABS_GAS, LT, RT) && !PAIR(ABS_HAT2Y, ABS_HAT2X, LT, RT) && z_free) PAIR(ABS_Z, ABS_RZ, LT, RT);
#undef PAIR
}
static void try_one(const char *file) {
  if (strncmp(file, "event", 5) || strlen(file) >= sizeof devices[0].file) return;
  for (int i = 0; i < VUI_PADS; i++) if (!strcmp(devices[i].file, file)) return;
  char path[sizeof VUI_INPUT_DIR + 40];
  snprintf(path, sizeof path, "%s/%s", VUI_INPUT_DIR, file);
  // To write as well, for the motors. Neither works for what isn't this user's: another seat's, or most keyboards.
  int fd = open(path, O_RDWR | O_NONBLOCK | O_CLOEXEC);
  if (fd < 0) fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
  if (fd < 0) return;
  device d = {.fd = fd, .shake = {.type = FF_RUMBLE, .id = -1}};
  unsigned long keys[BITS(KEY_CNT)] = {0}, axes[BITS(ABS_CNT)] = {0}, forces[BITS(FF_CNT)] = {0};
  char name[128] = "";
  struct input_id id = {0};
  ioctl(fd, EVIOCGBIT(EV_KEY, sizeof keys), keys);
  ioctl(fd, EVIOCGBIT(EV_ABS, sizeof axes), axes);
  ioctl(fd, EVIOCGBIT(EV_FF, sizeof forces), forces);
  ioctl(fd, EVIOCGNAME(sizeof name - 1), name);
  ioctl(fd, EVIOCGID, &id);
  int32_t pad = NONE;
  if (has(keys, BTN_GAMEPAD) && has(axes, ABS_X) && has(axes, ABS_Y)) pad = vui_told_pad(name);
  struct epoll_event e = {.events = EPOLLIN, .data.u32 = (uint32_t)pad};
  if (pad == NONE) {
    close(fd);
    return;
  }
  snprintf(d.file, sizeof d.file, "%s", file);
  d.by_place = id.vendor == 0x054c || id.vendor == 0x057e;
  d.shakes = has(forces, FF_RUMBLE);
  lay_out(&d, axes);
  devices[pad] = d;
  epoll_ctl(all, EPOLL_CTL_ADD, fd, &e);
  ask_all(pad);
}
static void look(void) {
  DIR *dir = opendir(VUI_INPUT_DIR);
  if (!dir) return;
  for (struct dirent *f; (f = readdir(dir));) try_one(f->d_name);
  closedir(dir);
}

static void read_pad(int32_t pad) {
  device *d = &devices[pad];
  struct input_event got[32];
  ssize_t n;
  while ((n = read(d->fd, got, sizeof got)) > 0) {
    for (size_t i = 0; i < (size_t)n / sizeof *got; i++) {
      const struct input_event *e = &got[i];
      if (e->type == EV_SYN && e->code == SYN_DROPPED) d->dropped = 1;
      else if (e->type == EV_SYN && e->code == SYN_REPORT && d->dropped) {
        d->dropped = 0;
        ask_all(pad);
      } else if (d->dropped) continue;
      // 2 is a key that repeats: a pad's don't, but nothing forbids it.
      else if (e->type == EV_KEY && e->value != 2) key(pad, e->code, e->value);
      else if (e->type == EV_ABS) axis(pad, e->code, e->value);
    }
  }
  if (n < 0 && (errno == EAGAIN || errno == EINTR)) return;
  // Pulled out.
  close(d->fd);
  *d = (device){0};
  vui_told_pad_gone(pad);
  // One more than there are places for may have waited.
  look();
}
static void read_watch(void) {
  _Alignas(struct inotify_event) char got[4096];
  ssize_t n;
  while ((n = read(watch, got, sizeof got)) > 0) {
    for (char *at = got; at < got + n;) {
      const struct inotify_event *e = (const struct inotify_event *)(void *)at;
      // Too much at once, and the rest was lost.
      if (e->mask & IN_Q_OVERFLOW) look();
      else if (e->len) try_one(e->name);
      at += sizeof *e + e->len;
    }
  }
}

int vui_pads_fd(void) { return all; }
void vui_pads_read(void) {
  struct epoll_event got[VUI_PADS + 1];
  int n = epoll_wait(all, got, VUI_PADS + 1, 0);
  for (int i = 0; i < n; i++) {
    if (got[i].data.u32 == VUI_PADS) read_watch();
    else if (devices[got[i].data.u32].file[0]) read_pad((int32_t)got[i].data.u32);
  }
}

void vui_os_pads_start(void) {
  all = epoll_create1(EPOLL_CLOEXEC);
  watch = inotify_init1(IN_CLOEXEC | IN_NONBLOCK);
  // A new device is root's at first: that it is this user's too is a change of its attributes.
  inotify_add_watch(watch, VUI_INPUT_DIR, IN_CREATE | IN_ATTRIB);
  struct epoll_event e = {.events = EPOLLIN, .data.u32 = VUI_PADS};
  epoll_ctl(all, EPOLL_CTL_ADD, watch, &e);
  look();
}
void vui_os_pads_stop(void) {
  for (int i = 0; i < VUI_PADS; i++) {
    if (devices[i].file[0]) close(devices[i].fd);
    devices[i] = (device){0};
  }
  close(watch);
  close(all);
  all = watch = -1;
}

int32_t vui_os_pad_rumble(int32_t pad, double strong, double weak, double seconds) {
  device *d = &devices[pad];
  if (!d->file[0] || !d->shakes) return 0;
  int on = seconds > 0 && (strong > 0 || weak > 0);
  if (!on && d->shake.id < 0) return 1;
  if (on) {
    d->shake.replay.length = (uint16_t)fmax(1, fmin(seconds * 1000, 0x7fff)); // the longest the kernel takes
    d->shake.u.rumble.strong_magnitude = (uint16_t)(fmin(fmax(strong, 0), 1) * 0xffff);
    d->shake.u.rumble.weak_magnitude = (uint16_t)(fmin(fmax(weak, 0), 1) * 0xffff);
    // The first time the kernel gives it a number; from then on the same one is changed.
    if (ioctl(d->fd, EVIOCSFF, &d->shake) < 0) return 0;
  }
  struct input_event play = {.type = EV_FF, .code = (uint16_t)d->shake.id, .value = on};
  return write(d->fd, &play, sizeof play) == sizeof play;
}
