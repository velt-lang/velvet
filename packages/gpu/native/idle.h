// Waiting until the GPU has done what it was given (idle.c), and what that needs of wgpu.c.
#ifndef VGPU_IDLE_H
#define VGPU_IDLE_H

#include "functions.h"
#include "gpu.h"

typedef struct vgpu_running {
  const vgpu_functions *w;
  WGPUDevice device;
  WGPUQueue queue;
} vgpu_running;
vgpu_running vgpu_runs(void);
void vgpu_send_written(void);          // what was written and waits for a submit, in one without commands
void vgpu_say_lost(void);              // in `vgpu_error`
void vgpu_impatient(int32_t times);    // after so many looks: gives the device up when it is too many

// Becomes 1 when all that was submitted until now is done. Only then may it be freed: wgpu writes to it.
int *vgpu_idle_later(void);
// Until the GPU has done everything; gives up when the device is lost.
void vgpu_idle_now(void);

#endif
