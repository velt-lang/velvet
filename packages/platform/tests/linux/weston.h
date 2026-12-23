// platform (internal): what wayland.c and wayland_drop.c beside this share: a compositor of the test's own, without a screen.
#include <sys/stat.h>

#include "../../native/linux/libs.h"
#include "server.h"

static char folder[] = "/tmp/velvet-weston-XXXXXX";
static void clean(void) {
  end_server();
  char all[64];
  static const char *const files[] = {"velvet-test", "velvet-test.lock"};
  for (int i = 0; i < 2; i++) snprintf(all, sizeof all, "%s/%s", folder, files[i]), unlink(all);
  rmdir(folder);
}
static void start_weston(void) {
  if (!mkdtemp(folder)) exit(1);
  atexit(clean);
  setenv("XDG_RUNTIME_DIR", folder, 1);
  setenv("WAYLAND_DISPLAY", "velvet-test", 1);
  start_server((char *[]){"weston", "--backend=headless", "--socket=velvet-test", "--idle-time=0", "--no-config", NULL}, -1);
  // It is there once somebody can connect.
  double until = vui_now() + 10;
  if (!vui_load_wayland()) puts("no libwayland-client"), exit(1);
  for (struct wl_display *d; !(d = wl_display_connect(NULL)); usleep(5000)) {
    if (vui_now() > until || waitpid(server, NULL, WNOHANG)) puts("Weston didn't start"), exit(1);
  }
}
