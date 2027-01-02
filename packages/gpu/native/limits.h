// What one shader may have (limits.c): asked of the GPU for a new device, and said plainly when a shader has more.
#ifndef VGPU_LIMITS_H
#define VGPU_LIMITS_H

#include "functions.h"

// Fills in the features to ask for, of those this GPU has, and gives how many; whether passes can be timed, and whether there
// are arrays of textures. It also keeps what kind of GPU it is, for `vgpu_adapter_kind`.
enum { VGPU_USEFUL = 5 };
size_t vgpu_features(const vgpu_functions *w, WGPUAdapter a, WGPUFeatureName wanted[VGPU_USEFUL], int32_t *clock, int *arrays);
// What to ask of a GPU that has `has` (all 0 when it doesn't say): no more than there is, or the device is refused.
// `arrays`: whether it can have arrays of textures. `ask` has a WGPUNativeLimits after it.
void vgpu_limits_ask(const WGPULimits *has, int arrays, WGPULimits *ask);
// What the new device lets a shader have.
void vgpu_limits_got(const WGPULimits *got);
// `error` in plain words, if it is wgpu's for a pipeline whose shader has too much of something.
void vgpu_limits_say(char *error, size_t size);

#endif
