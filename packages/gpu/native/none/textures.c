// Textures, their views and samplers of the GPU that isn't there.
#include "none.h"

const struct none_format none_formats[] = {
    {WGPUTextureFormat_BGRA8Unorm, "bgra8", 4, 0, 0, 1},
    {WGPUTextureFormat_RGBA8Unorm, "rgba8", 4, 0, 0, 1},
    {WGPUTextureFormat_R8Unorm, "r8", 1, 0, 0, 1},
    {WGPUTextureFormat_RGBA16Float, "rgba16f", 8, 0, 0, 1},
    {WGPUTextureFormat_Depth32Float, "depth32f", 4, 1, 0, 0},
    {WGPUTextureFormat_BGRA8UnormSrgb, "bgra8-srgb", 4, 0, 0, 1},
    {WGPUTextureFormat_RGBA8UnormSrgb, "rgba8-srgb", 4, 0, 0, 1},
    {WGPUTextureFormat_R16Float, "r16f", 2, 0, 0, 1},
    {WGPUTextureFormat_RG16Float, "rg16f", 4, 0, 0, 1},
    {WGPUTextureFormat_R32Float, "r32f", 4, 0, 0, 0},
    {WGPUTextureFormat_RG32Float, "rg32f", 8, 0, 0, 0},
    {WGPUTextureFormat_RGBA32Float, "rgba32f", 16, 0, 0, 0},
    {WGPUTextureFormat_Depth24PlusStencil8, "depth24-stencil8", 4, 1, 1, 0},
    {WGPUTextureFormat_Undefined, "none", 0, 0, 0, 0}}; // the last: also for what isn't here
int32_t none_find(WGPUTextureFormat f) {
  int32_t i = 0;
  while (none_formats[i].format != f && none_formats[i].format != WGPUTextureFormat_Undefined) i++;
  return i;
}

static uint32_t most_mips(uint32_t width, uint32_t height) {
  uint32_t n = 1;
  for (uint32_t side = width > height ? width : height; side > 1; side >>= 1) n++;
  return n;
}
WGPUTexture none_DeviceCreateTexture(WGPUDevice d, const WGPUTextureDescriptor *p) {
  if (!none_alive(d)) return NULL;
  WGPUExtent3D s = p->size;
  uint32_t n = s.depthOrArrayLayers;
  const char *why = NULL;
  if (!s.width || !s.height || !n) why = "an empty texture";
  else if (s.width > MOST_SIDE || s.height > MOST_SIDE || n > MOST_LAYERS) why = "at most 8192 pixels a side and 256 layers";
  else if (!FORMAT(p->format).bytes) why = "no format";
  else if (!p->usage) why = "a texture for no use";
  else if (!p->mipLevelCount || p->mipLevelCount > most_mips(s.width, s.height)) why = "more levels than its size has";
  else if (p->sampleCount != 1 && p->sampleCount != 4) why = "1 or 4 samples";
  else if (p->sampleCount == 4 && (p->mipLevelCount > 1 || n > 1)) why = "4 samples have one level and layer";
  else if (p->sampleCount == 4 && !(p->usage & WGPUTextureUsage_RenderAttachment)) why = "4 samples are for a target";
  if (why) {
    none_refuse(d, "%s: %ux%u, %u layers, %u levels, %u samples, %s", why, s.width, s.height, n, p->mipLevelCount,
           p->sampleCount, FORMAT(p->format).name);
    return NULL;
  }
  WGPUTexture t = none_object(sizeof *t, d);
  *t = (struct WGPUTextureImpl){.h = {1, d}, .width = s.width, .height = s.height, .layers = n, .mips = p->mipLevelCount,
                                .samples = p->sampleCount, .format = p->format, .usage = p->usage};
  for (uint32_t i = 0; i < t->mips; i++) {
    t->bytes += (int64_t)at_level(s.width, i) * at_level(s.height, i) * n * t->samples * FORMAT(p->format).bytes;
  }
  none_live += t->bytes;
  none_say(NULL, "texture %ux%u %s%s", s.width, s.height, FORMAT(p->format).name, none_name_of(p->label).text);
  return t;
}
void none_TextureAddRef(WGPUTexture t) { keep(t); }
void none_TextureRelease(WGPUTexture t) {
  if (!last(t)) return;
  none_live -= t->bytes;
  if (t->surface) {
    if (t->surface->frame == t) t->surface->frame = NULL;
    t->surface->frames--;
    none_SurfaceRelease(t->surface);
  }
  free(t);
}
WGPUTextureView none_TextureCreateView(WGPUTexture t, const WGPUTextureViewDescriptor *p) {
  WGPUDevice d = t->h.device;
  if (!none_alive(d)) return NULL;
  WGPUTextureViewDescriptor all = {.mipLevelCount = 1, .arrayLayerCount = 1, .dimension = WGPUTextureViewDimension_2D};
  if (!p) p = &all;
  uint32_t n = p->arrayLayerCount;
  const char *why = NULL;
  if (!p->mipLevelCount || p->baseMipLevel + p->mipLevelCount > t->mips) why = "levels it hasn't";
  else if (!n || p->baseArrayLayer + n > t->layers) why = "layers it hasn't";
  else if (p->dimension == WGPUTextureViewDimension_2D && n != 1) why = "a flat view of several layers";
  else if (p->dimension == WGPUTextureViewDimension_Cube && n != 6) why = "a cube has 6 layers";
  else if (p->dimension == WGPUTextureViewDimension_CubeArray && n % 6) why = "cubes have 6 layers each";
  else if ((p->dimension == WGPUTextureViewDimension_Cube || p->dimension == WGPUTextureViewDimension_CubeArray) && t->width != t->height) why = "a cube's faces are squares";
  if (why) {
    none_refuse(d, "a view: %s (%u levels, %u layers)", why, t->mips, t->layers);
    return NULL;
  }
  WGPUTextureView v = none_object(sizeof *v, d);
  v->texture = keep(t);
  v->mip = p->baseMipLevel;
  v->mips = p->mipLevelCount;
  v->layers = n;
  v->dimension = p->dimension;
  return v;
}
void none_TextureViewRelease(WGPUTextureView v) {
  if (!last(v)) return;
  none_TextureRelease(v->texture);
  free(v);
}
const char *none_part(WGPUDevice d, const WGPUTexelCopyTextureInfo *i, const WGPUExtent3D *s, WGPUTextureUsage use) {
  WGPUTexture t = i->texture;
  if (t->h.device != d) return "the texture is another device's";
  if (!(t->usage & use)) return use == WGPUTextureUsage_CopySrc ? "the texture is not for reading" : "the texture is not for writing";
  if (t->samples != 1) return "a texture of 4 samples can't be copied";
  if (i->mipLevel >= t->mips || i->origin.x + s->width > at_level(t->width, i->mipLevel) ||
      i->origin.y + s->height > at_level(t->height, i->mipLevel) || i->origin.z + s->depthOrArrayLayers > t->layers) {
    return "a part outside the texture";
  }
  return NULL;
}
void none_QueueWriteTexture(WGPUQueue q, const WGPUTexelCopyTextureInfo *to, const void *data, size_t size,
                                   const WGPUTexelCopyBufferLayout *from, const WGPUExtent3D *s) {
  (void)data;
  WGPUDevice d = q->h.device;
  if (!none_alive(d)) return;
  const char *why = none_part(d, to, s, WGPUTextureUsage_CopyDst);
  uint64_t row = (uint64_t)s->width * FORMAT(to->texture->format).bytes;
  if (!why && FORMAT(to->texture->format).depth) why = "a depth texture can't be written";
  if (!why && s->height && (from->bytesPerRow < row || size < (uint64_t)from->bytesPerRow * (s->height - 1) + row)) {
    why = "less data than the part has";
  }
  if (why) none_refuse(d, "a write of %ux%u at %u,%u: %s", s->width, s->height, to->origin.x, to->origin.y, why);
  else none_say(NULL, "write texture %u,%u %ux%u", to->origin.x, to->origin.y, s->width, s->height);
}
WGPUSampler none_DeviceCreateSampler(WGPUDevice d, const WGPUSamplerDescriptor *p) {
  if (!none_alive(d)) return NULL;
  int smooth = p->magFilter == WGPUFilterMode_Linear && p->minFilter == WGPUFilterMode_Linear &&
               p->mipmapFilter == WGPUMipmapFilterMode_Linear;
  if (!p->maxAnisotropy || (p->maxAnisotropy > 1 && !smooth)) {
    none_refuse(d, "a sampler of anisotropy %u: at least 1, and more only when all is smooth", p->maxAnisotropy);
    return NULL;
  }
  WGPUSampler s = none_object(sizeof *s, d);
  s->compares = p->compare != WGPUCompareFunction_Undefined;
  return s;
}
void none_SamplerRelease(WGPUSampler s) { if (last(s)) free(s); }
