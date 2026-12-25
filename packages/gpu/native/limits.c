// What one shader may have: limits.h, and the functions of gpu.h that tell it.
#include "limits.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gpu.h"

// WebGPU promises a shader so much on every GPU. Most have more, but only for who asks.
enum { SURE_BUFFERS = 8, SURE_TEXTURES = 16 };
enum { ENOUGH_BUFFERS = 16, ENOUGH_TEXTURES = 64 };
static int32_t most_buffers, most_textures, least;

static void more(uint32_t has, uint32_t sure, uint32_t enough, uint32_t *ask) {
  if (has > sure) *ask = has < enough ? has : enough;
}
void vgpu_limits_ask(const WGPULimits *has, WGPULimits *ask) {
  if (least) return;
  more(has->maxStorageBuffersPerShaderStage, SURE_BUFFERS, ENOUGH_BUFFERS, &ask->maxStorageBuffersPerShaderStage);
  more(has->maxSampledTexturesPerShaderStage, SURE_TEXTURES, ENOUGH_TEXTURES, &ask->maxSampledTexturesPerShaderStage);
}
void vgpu_limits_got(const WGPULimits *got) {
  most_buffers = (int32_t)got->maxStorageBuffersPerShaderStage;
  most_textures = (int32_t)got->maxSampledTexturesPerShaderStage;
}
int32_t vgpu_most_buffers(void) { return most_buffers; }
int32_t vgpu_most_textures(void) { return most_textures; }
void vgpu_test_least(int32_t on) { least = on; }

// wgpu's words (its `BindingTypeMaxCountError`) name a limit that nobody here can set.
void vgpu_limits_say(char *error, size_t size) {
  static const struct { const char *kind, *name; } kinds[] = {{"SampledTextures ", "textures"},
                                                              {"StorageBuffers ", "storage buffers"},
                                                              {"UniformBuffers ", "uniform buffers"},
                                                              {"StorageTextures ", "storage textures"},
                                                              {"Samplers ", "samplers"}};
  static const char type[] = "Too many bindings of type ", limit[] = "limit is ", count[] = "count was ";
  const char *kind = strstr(error, type), *most = kind ? strstr(kind, limit) : NULL, *has = most ? strstr(most, count) : NULL;
  if (!has) return;
  kind += sizeof type - 1;
  int can = atoi(most + sizeof limit - 1), wants = atoi(has + sizeof count - 1);
  for (size_t i = 0; i < sizeof kinds / sizeof *kinds; i++) {
    if (strncmp(kind, kinds[i].kind, strlen(kinds[i].kind))) continue;
    snprintf(error, size, "the shader has %d %s, and this graphics card lets one have %d", wants, kinds[i].name, can);
    return;
  }
}
