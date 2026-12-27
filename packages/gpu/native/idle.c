// Waiting until the GPU has done what it was given: on the spot, or asked for now and then.
#include "idle.h"

#include <stdlib.h>

#include "os.h"

static void on_idle(WGPUQueueWorkDoneStatus status, WGPUStringView message, void *a, void *b) {
  (void)status; (void)message; (void)b;
  *(int *)a = 1;
}
int *vgpu_idle_later(void) {
  vgpu_running r = vgpu_runs();
  int *idle = calloc(1, sizeof *idle);
  r.w->QueueOnSubmittedWorkDone(r.queue, (WGPUQueueWorkDoneCallbackInfo){.mode = WGPUCallbackMode_AllowSpontaneous,
                                                                         .callback = on_idle, .userdata1 = idle});
  return idle;
}
void vgpu_idle_now(void) {
  int *idle = vgpu_idle_later();
  vgpu_running r = vgpu_runs();
  for (int32_t i = 0; !*idle && !vgpu_lost(); i++) {
    r.w->DevicePoll(r.device, 0, NULL);
    if (*idle) break;
    vgpu_os_nap();
    vgpu_impatient(i);
  }
  if (*idle) free(idle); // else wgpu may still write to it
}

struct vgpu_idle {
  int32_t generation, asked;
  int *idle;
};
vgpu_idle *vgpu_idle_new(void) {
  if (vgpu_submit() || vgpu_lost()) return NULL;
  // Written, but not sent with any commands. (No submit without need: some drivers keep the thread in one until the one before is done.)
  if (vgpu_unsent()) vgpu_send_written();
  vgpu_idle *i = calloc(1, sizeof *i);
  i->generation = vgpu_generation();
  i->idle = vgpu_idle_later();
  return i;
}
int32_t vgpu_idle_done(vgpu_idle *i) {
  if (vgpu_lost() || i->generation != vgpu_generation()) {
    vgpu_say_lost();
    return -1;
  }
  if (!*i->idle) {
    vgpu_running r = vgpu_runs();
    vgpu_impatient(++i->asked);
    r.w->DevicePoll(r.device, 0, NULL);
    // (Noticed in there, a loss ends what waits as well.)
    if (vgpu_lost()) return -1;
  }
  return *i->idle;
}
void vgpu_idle_free(vgpu_idle *i) {
  if (*i->idle) free(i->idle); // else wgpu may still write to it
  free(i);
}
