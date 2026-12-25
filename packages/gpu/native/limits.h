// What one shader may have (limits.c): asked of the GPU for a new device, and said plainly when a shader has more.
#ifndef VGPU_LIMITS_H
#define VGPU_LIMITS_H

#include "functions.h"

// What to ask of a GPU that has `has` (all 0 when it doesn't say): no more than there is, or the device is refused.
void vgpu_limits_ask(const WGPULimits *has, WGPULimits *ask);
// What the new device lets a shader have.
void vgpu_limits_got(const WGPULimits *got);
// `error` in plain words, if it is wgpu's for a pipeline whose shader has too much of something.
void vgpu_limits_say(char *error, size_t size);

#endif
