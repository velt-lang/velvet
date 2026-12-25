// What a pipeline's description says, in wgpu's words (states.c).
#ifndef VGPU_STATES_H
#define VGPU_STATES_H

#include "functions.h"
#include "gpu.h"

// By VGPU_FORMAT_*; `bytes` of a pixel, 0: nobody may read or write any.
extern const struct vgpu_format { WGPUTextureFormat format; uint32_t bytes; } vgpu_formats[VGPU_FORMAT_DEPTH24_STENCIL8 + 1];
const WGPUBlendState *vgpu_blend_of(int32_t blend); // NULL: nothing is mixed
WGPUCompareFunction vgpu_compare_of(int32_t c);
WGPUStencilFaceState vgpu_face_of(const vgpu_stencil *f);

#endif
