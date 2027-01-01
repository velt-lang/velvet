// What a GPU is and what one shader may have: limits.h, and the functions of gpu.h that tell it.
#include "limits.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gpu.h"

// WebGPU promises a shader so much on every GPU. Most have more, but only for who asks.
enum { SURE_BUFFERS = 8, SURE_TEXTURES = 16 };
enum { ENOUGH_BUFFERS = 16, ENOUGH_TEXTURES = 64, ENOUGH_IN_ARRAY = 1024 };
static int32_t most_buffers, most_textures, most_in_array, least, adapter_kind;

size_t vgpu_features(const vgpu_functions *w, WGPUAdapter a, WGPUFeatureName wanted[VGPU_USEFUL], int32_t *clock, int *arrays) {
  most_in_array = 0; // until this device has said it
  // Not every GPU can filter 32-bit floats; without it such a texture is read with textureLoad. The last three make arrays of
  // textures, and only together.
  static const int32_t useful[VGPU_USEFUL] = {WGPUFeatureName_Float32Filterable, WGPUFeatureName_TimestampQuery,
                                              WGPUNativeFeature_TextureBindingArray, WGPUNativeFeature_PartiallyBoundBindingArray,
                                              WGPUNativeFeature_SampledTextureAndStorageBufferArrayNonUniformIndexing};
  size_t n = 0;
  int can[VGPU_USEFUL];
  for (size_t i = 0; i < VGPU_USEFUL; i++) {
    can[i] = w->AdapterHasFeature(a, (WGPUFeatureName)useful[i]) != 0;
    if (can[i]) wanted[n++] = (WGPUFeatureName)useful[i];
  }
  WGPUAdapterInfo info = {0};
  if (w->AdapterGetInfo(a, &info) == WGPUStatus_Success) {
    adapter_kind = info.adapterType == WGPUAdapterType_IntegratedGPU ? 1 : info.adapterType == WGPUAdapterType_DiscreteGPU ? 2
                   : info.adapterType == WGPUAdapterType_CPU ? 3 : 0;
    w->AdapterInfoFreeMembers(info);
  }
  *clock = can[1];
  *arrays = can[2] && can[3] && can[4];
  return n;
}

static void more(uint32_t has, uint32_t sure, uint32_t enough, uint32_t *ask) {
  if (has > sure) *ask = has < enough ? has : enough;
}
static WGPUNativeLimits *native_of(const WGPULimits *l) { return (WGPUNativeLimits *)(void *)l->nextInChain; }
void vgpu_limits_ask(const WGPULimits *has, int arrays, WGPULimits *ask) {
  if (least) return;
  if (arrays) {
    uint32_t most = native_of(has)->maxBindingArrayElementsPerShaderStage;
    native_of(ask)->maxBindingArrayElementsPerShaderStage = most < ENOUGH_IN_ARRAY ? most : ENOUGH_IN_ARRAY;
    most_in_array = (int32_t)native_of(ask)->maxBindingArrayElementsPerShaderStage;
  }
  more(has->maxStorageBuffersPerShaderStage, SURE_BUFFERS, ENOUGH_BUFFERS, &ask->maxStorageBuffersPerShaderStage);
  more(has->maxSampledTexturesPerShaderStage, SURE_TEXTURES, ENOUGH_TEXTURES, &ask->maxSampledTexturesPerShaderStage);
}
void vgpu_limits_got(const WGPULimits *got) {
  most_buffers = (int32_t)got->maxStorageBuffersPerShaderStage;
  most_textures = (int32_t)got->maxSampledTexturesPerShaderStage;
}
int32_t vgpu_adapter_kind(void) { return adapter_kind; }
int32_t vgpu_most_buffers(void) { return most_buffers; }
int32_t vgpu_most_textures(void) { return most_textures; }
int32_t vgpu_most_in_array(void) { return most_in_array; }
void vgpu_test_least(int32_t on) { least = on; }

// wgpu's words (its `BindingTypeMaxCountError`) name a limit that nobody here can set.
void vgpu_limits_say(char *error, size_t size) {
  static const struct { const char *kind, *name; } kinds[] = {{"SampledTextures ", "textures"},
                                                              {"StorageBuffers ", "storage buffers"},
                                                              {"UniformBuffers ", "uniform buffers"},
                                                              {"StorageTextures ", "storage textures"},
                                                              {"Samplers ", "samplers"},
                                                              {"BindingArrayElements ", "textures in arrays"}};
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
