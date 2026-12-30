// gpu (internal): what a surface leaves in a window that has an alpha, and in one that hasn't, which no test in Velt can
// bring about: its windows have none. On an X server of its own (Xvfb), where nobody sees it. linux.test.velt builds and
// runs it where there is a GPU. Prints what doesn't hold, and gives 1; 77: this machine has no Xvfb.
#define _GNU_SOURCE
#include <dlfcn.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "gpu.h"
#include "linux/handle.h"

static int wrong;
#define HOLDS(what) do { if (!(what)) wrong = 1, printf("%d: %s\n", __LINE__, #what); } while (0)

static pid_t server;
static void end_server(void) { if (server > 0) kill(server, SIGTERM), waitpid(server, NULL, 0); }
static void start_server(void) {
  int number[2];
  char fd[12], name[16] = ":";
  if (pipe(number)) exit(1);
  snprintf(fd, sizeof fd, "%d", number[1]);
  server = fork();
  if (server < 0) perror("fork"), exit(1); // `kill(-1, …)` would end every program of the user
  if (!server) {
    prctl(PR_SET_PDEATHSIG, SIGTERM);
    close(number[0]);
    if (!freopen("/dev/null", "w", stdout) || !freopen("/dev/null", "w", stderr)) _exit(1);
    execlp("Xvfb", "Xvfb", "-displayfd", fd, "-screen", "0", "64x64x24", "-noreset", "-nolisten", "tcp", (char *)NULL);
    _exit(77);
  }
  close(number[1]);
  // Its number, once it takes programs in, to the end of the line, which comes by itself. Nothing: it couldn't start, or
  // isn't there.
  size_t n = 1;
  int how = 0;
  while (n < sizeof name - 1 && read(number[0], name + n, 1) == 1 && name[n] != '\n') n++;
  if (n < 2 || name[n] != '\n') waitpid(server, &how, 0), exit(WIFEXITED(how) && WEXITSTATUS(how) == 77 ? 77 : 1);
  atexit(end_server);
  name[n] = 0;
  close(number[0]);
  setenv("DISPLAY", name, 1);
}

// Xlib's, of which this needs too little for its headers.
typedef struct {
  void *visual;
  unsigned long id;
  int screen, depth, class;
  unsigned long masks[3];
  int colours, bits;
} visual_info;
typedef struct {
  unsigned long background_pixmap, background, border_pixmap, border;
  int gravity[3];
  unsigned long planes, pixel;
  int save_under;
  long events, not_passed;
  int override;
  unsigned long colormap, cursor;
} attributes;
static void *x, *display;
#define X(give, name, ...) ((give(*)())dlsym(x, name))(__VA_ARGS__)
enum { TRUE_COLOUR = 4, IN_OUT = 1, BORDER = 1 << 3, OVERRIDE = 1 << 9, COLORMAP = 1 << 13, Z_PIXMAP = 2 };

static unsigned long root;
static linux_handle handle = {.kind = HANDLE_X11, .shown = 1};
static void *window_of(int depth) {
  visual_info v = {0};
  if (!X(int, "XMatchVisualInfo", display, 0, depth, TRUE_COLOUR, &v)) return NULL;
  attributes a = {.override = 1};
  a.colormap = X(unsigned long, "XCreateColormap", display, root, v.visual, 0);
  handle.display = display;
  handle.window = X(unsigned long, "XCreateWindow", display, root, 0, 0, 8u, 8u, 0u, depth, IN_OUT, v.visual,
                    (unsigned long)(BORDER | OVERRIDE | COLORMAP), &a);
  X(int, "XMapWindow", display, handle.window);
  X(int, "XSync", display, 0);
  return &handle;
}
// Draws the window full of a half see-through blue, and waits until it has that pixel.
static int shows(vgpu_surface *s, unsigned long pixel) {
  struct timespec nap = {0, 5000000};
  for (int i = 0; i < 1000; i++) {
    vgpu_texture *t = vgpu_surface_acquire(s);
    if (t) {
      vgpu_pass_desc into = {.color = t, .clear = 1, .b = 0.5, .a = 0.5};
      vgpu_pass_begin(&into);
      vgpu_pass_end();
      vgpu_submit();
      vgpu_surface_present(s);
    }
    void *image = X(void *, "XGetImage", display, handle.window, 0, 0, 8u, 8u, ~0ul, Z_PIXMAP);
    unsigned long is = image ? X(unsigned long, "XGetPixel", image, 4, 4) : 0;
    if (image) X(int, "XDestroyImage", image);
    if (is == pixel) return 1;
    nanosleep(&nap, NULL);
  }
  return 0;
}
static int configure(vgpu_surface *s, int clear) { return vgpu_surface_configure(s, 8, 8, VGPU_FORMAT_BGRA8, 1, 2, clear); }

int main(void) {
  alarm(60);
  start_server();
  x = dlopen("libX11.so.6", RTLD_NOW);
  display = x ? X(void *, "XOpenDisplay", (char *)NULL) : NULL;
  if (!display) return printf("no connection to the X server\n");
  root = X(unsigned long, "XDefaultRootWindow", display);
  const char *named = getenv("VELVET_WGPU_LIB");
  if (vgpu_open(named ? named : "")) return printf("%s\n", vgpu_error());

  // One without an alpha says that it can't, where wgpu would end the program, and goes on.
  vgpu_surface *plain = vgpu_surface_new(window_of(24));
  HOLDS(plain && configure(plain, 1) && strstr(vgpu_error(), "nothing behind this window"));
  HOLDS(!configure(plain, 0) && shows(plain, 0x000080));
  vgpu_surface_free(plain);

  // One with an alpha keeps it, with colours as they were drawn; and is as good for a program that asks for nothing.
  vgpu_surface *clear = vgpu_surface_new(window_of(32));
  HOLDS(clear && !configure(clear, 1) && shows(clear, 0x80000080));
  HOLDS(!configure(clear, 0) && shows(clear, 0x80000080));
  vgpu_surface_free(clear);
  fflush(stdout);
  return wrong;
}
