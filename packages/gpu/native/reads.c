// Reading back, by what gpu.h has of it: waiting for it, and half floats made whole. The reading itself is in wgpu.c.
#include "gpu.h"
#include "os.h"

int32_t vgpu_read_wait(vgpu_read *r) {
  int32_t done;
  while (!(done = vgpu_read_done(r))) vgpu_os_nap();
  return done;
}
int32_t vgpu_read_take_halves(vgpu_read *r, float *into, uint64_t count) {
  // Read into the second half of `into` and widened from the front: no value is written before it is read.
  _Float16 *half = (_Float16 *)into + count;
  if (vgpu_read_take(r, half, count * sizeof *half)) return 1;
  for (uint64_t i = 0; i < count; i++) into[i] = (float)half[i];
  return 0;
}
