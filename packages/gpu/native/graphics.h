// velvet-gpu (internal): what the crate in native/graphics gives: wgpu-native, linked in.
#pragma once
// The function that finds those of wgpu-native by their names, `void *find(const char *name)`; NULL from it: there is none.
const void *velvet_wgpu_finder(void);
