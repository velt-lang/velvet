// The layout of a pipeline whose shader has an array of textures (layouts.c). wgpu makes it from the shader for all others, and
// never for these.
#ifndef VGPU_LAYOUTS_H
#define VGPU_LAYOUTS_H

#include "functions.h"
#include "wgsl.h"

// The text, read, if it has an array of textures; else NULL, also for one that only speaks of them, in a comment say. To be freed.
wgsl *vgpu_array_text(const char *text, size_t length);
// What is wrong with the text, which has an array, for a GPU that takes `most` textures in one; NULL: nothing. Good until this
// thread's next call.
const char *vgpu_array_wrong(const wgsl *s, int32_t most);
// For the functions `vertex` and `fragment` ("": none), or with no `fragment` (NULL) the one that computes. NULL with the reason
// in `error`; or wgpu refused it, and told the device's callback.
WGPUPipelineLayout vgpu_layout_new(const vgpu_functions *w, WGPUDevice d, const wgsl *s, const char *vertex, const char *fragment,
                                   char *error, size_t size);

// Which of a pipeline's arrays of textures have to be full, and how long those are: the ones with something behind them in their
// group. Direct3D 12 counts from the array's length to what is behind it, but wgpu puts that right after the last texture bound,
// so with empty places it would be missed. A group's samplers count too, whatever their numbers: the samplers are kept elsewhere,
// but wgpu puts a list of which they are behind all else of the group. The other arrays are left as they are: each time a group
// is bound costs as much as it has places, 0.1 ms for a thousand.
typedef struct vgpu_arrays vgpu_arrays;
// For the same functions as `vgpu_layout_new`; NULL when there is no such array, or no text. To be freed.
vgpu_arrays *vgpu_arrays_of(const wgsl *s, const char *vertex, const char *fragment);
// How many textures to put at a binding that is given `given`: as many, or all that such an array has.
uint64_t vgpu_array_places(const vgpu_arrays *a, int32_t group, int32_t binding, uint64_t given);
// Makes `e` one for an array of `places` textures, whose views go into what it returns. To be freed when the group is made.
WGPUTextureView *vgpu_array_entry(WGPUBindGroupEntry *e, WGPUBindGroupEntryExtras *list, uint64_t places);

#endif
