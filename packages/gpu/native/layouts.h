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

#endif
