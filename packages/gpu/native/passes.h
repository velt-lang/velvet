// The pass that is open now, for passes.c, from wgpu.c.
#ifndef VGPU_PASSES_H
#define VGPU_PASSES_H

#include "functions.h"
#include "gpu.h"

typedef struct vgpu_opened {
  const vgpu_functions *w;
  WGPURenderPassEncoder pass;     // NULL: none is open
  WGPUComputePassEncoder compute; // the same
} vgpu_opened;
vgpu_opened vgpu_now(void);
// Its buffer; NULL where it has none any more, and then what is recorded is spoiled.
WGPUBuffer vgpu_good(vgpu_buffer *b);

#endif
