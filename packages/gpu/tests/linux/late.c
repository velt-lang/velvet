// gpu (internal): what a device that is gone still says, too late: that it is lost, after another came; and the answer to a
// read that nobody waits for any more. No test in Velt can bring either about at will. On the device that draws nothing;
// linux.test.velt builds and runs it. Prints what doesn't hold, and gives 1.
#include <stdlib.h>

// Whether the one that is watched was given back.
static void *watched;
static int given_back;
static void watched_free(void *p) {
  if (p && p == watched) given_back++;
  free(p);
}
#define free watched_free
#include "../../native/wgpu.c"
#undef free

static int wrong;
#define HOLDS(what) do { if (!(what)) wrong = 1, printf("%d: %s\n", __LINE__, #what); } while (0)

int main(void) {
  if (vgpu_open_none()) return printf("%s\n", vgpu_error());
  vgpu_buffer *b = vgpu_buffer_new(16, VGPU_BUFFER_STORAGE | VGPU_BUFFER_READ);
  HOLDS(b);

  // Given up while its device is there: it is called off at once.
  vgpu_read *read = vgpu_buffer_read_start(b, 0, 16);
  HOLDS(read);
  watched = read;
  vgpu_read_free(read);
  HOLDS(given_back == 1);

  // Given up when that is lost: the answer comes later, and it goes with it.
  read = vgpu_buffer_read_start(b, 0, 16);
  HOLDS(read);
  WGPUDevice old = device;
  w.DeviceAddRef(old);
  vgpu_lose();
  watched = read;
  given_back = 0;
  vgpu_read_free(read);
  HOLDS(!given_back);
  w.DevicePoll(old, 0, NULL);
  HOLDS(given_back == 1);

  // Another device comes, and somebody still asks the old one for something, as a thread does that makes a pipeline on it.
  HOLDS(lost && !vgpu_reopen() && !lost && device != old);
  WGPUBufferDescriptor d = {.usage = WGPUBufferUsage_Storage, .size = 16};
  HOLDS(!w.DeviceCreateBuffer(old, &d));
  HOLDS(!lost);
  w.DeviceRelease(old);
  vgpu_buffer_free(b);
  return wrong;
}
