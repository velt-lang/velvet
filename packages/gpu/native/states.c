// states.h.
#include "states.h"

const struct vgpu_format vgpu_formats[VGPU_FORMAT_DEPTH24_STENCIL8 + 1] = {
    [VGPU_FORMAT_NONE] = {WGPUTextureFormat_Undefined, 0},
    [VGPU_FORMAT_BGRA8] = {WGPUTextureFormat_BGRA8Unorm, 4},
    [VGPU_FORMAT_RGBA8] = {WGPUTextureFormat_RGBA8Unorm, 4},
    [VGPU_FORMAT_R8] = {WGPUTextureFormat_R8Unorm, 1},
    [VGPU_FORMAT_RGBA16F] = {WGPUTextureFormat_RGBA16Float, 8},
    [VGPU_FORMAT_DEPTH32F] = {WGPUTextureFormat_Depth32Float, 4},
    [VGPU_FORMAT_BGRA8_SRGB] = {WGPUTextureFormat_BGRA8UnormSrgb, 4},
    [VGPU_FORMAT_RGBA8_SRGB] = {WGPUTextureFormat_RGBA8UnormSrgb, 4},
    [VGPU_FORMAT_R16F] = {WGPUTextureFormat_R16Float, 2},
    [VGPU_FORMAT_RG16F] = {WGPUTextureFormat_RG16Float, 4},
    [VGPU_FORMAT_R32F] = {WGPUTextureFormat_R32Float, 4},
    [VGPU_FORMAT_RG32F] = {WGPUTextureFormat_RG32Float, 8},
    [VGPU_FORMAT_RGBA32F] = {WGPUTextureFormat_RGBA32Float, 16},
    [VGPU_FORMAT_DEPTH24_STENCIL8] = {WGPUTextureFormat_Depth24PlusStencil8, 0}}; // no layout anyone may read

const WGPUBlendState *vgpu_blend_of(int32_t blend) {
#define MIX(from, to) {WGPUBlendOperation_Add, WGPUBlendFactor_##from, WGPUBlendFactor_##to}
#define LARGER {WGPUBlendOperation_Max, WGPUBlendFactor_One, WGPUBlendFactor_One}
  static const WGPUBlendState blends[] = {{MIX(One, OneMinusSrcAlpha), MIX(One, OneMinusSrcAlpha)},
                                          {MIX(One, OneMinusSrcAlpha), MIX(One, OneMinusSrcAlpha)},
                                          {MIX(One, One), MIX(One, One)},
                                          {MIX(Dst, OneMinusSrcAlpha), MIX(One, OneMinusSrcAlpha)},
                                          {MIX(One, OneMinusSrcAlpha), LARGER},
                                          {MIX(One, One), LARGER}};
#undef LARGER
#undef MIX
  return blend ? &blends[blend] : NULL;
}

WGPUCompareFunction vgpu_compare_of(int32_t c) {
  switch (c) {
    case VGPU_COMPARE_LESS: return WGPUCompareFunction_Less;
    case VGPU_COMPARE_LESS_EQUAL: return WGPUCompareFunction_LessEqual;
    case VGPU_COMPARE_GREATER: return WGPUCompareFunction_Greater;
    case VGPU_COMPARE_GREATER_EQUAL: return WGPUCompareFunction_GreaterEqual;
    case VGPU_COMPARE_EQUAL: return WGPUCompareFunction_Equal;
    case VGPU_COMPARE_NOT_EQUAL: return WGPUCompareFunction_NotEqual;
    case VGPU_COMPARE_NEVER: return WGPUCompareFunction_Never;
  }
  return WGPUCompareFunction_Always;
}

WGPUStencilFaceState vgpu_face_of(const vgpu_stencil *f) {
  static const WGPUStencilOperation ops[] = {
      [VGPU_STENCIL_KEEP] = WGPUStencilOperation_Keep, [VGPU_STENCIL_ZERO] = WGPUStencilOperation_Zero,
      [VGPU_STENCIL_REPLACE] = WGPUStencilOperation_Replace, [VGPU_STENCIL_INVERT] = WGPUStencilOperation_Invert,
      [VGPU_STENCIL_INCREMENT] = WGPUStencilOperation_IncrementClamp,
      [VGPU_STENCIL_DECREMENT] = WGPUStencilOperation_DecrementClamp,
      [VGPU_STENCIL_INCREMENT_WRAP] = WGPUStencilOperation_IncrementWrap,
      [VGPU_STENCIL_DECREMENT_WRAP] = WGPUStencilOperation_DecrementWrap};
  return (WGPUStencilFaceState){vgpu_compare_of(f->compare), ops[f->fail], ops[f->depth_fail], ops[f->pass]};
}
