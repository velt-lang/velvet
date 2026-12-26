// layouts.h. A shader's text says all that a layout needs (wgsl.h): what is where, and which function uses it.
#include "layouts.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST_GROUPS = 4 };

static const char word[] = "binding_array";
static int spoken_of(const char *text, size_t length) {
  for (const char *at = text, *end = text + length; (at = memchr(at, 'b', (size_t)(end - at))); at++)
    if ((size_t)(end - at) >= sizeof word - 1 && !memcmp(at, word, sizeof word - 1)) return 1;
  return 0;
}
wgsl *vgpu_array_text(const char *text, size_t length) {
  if (!spoken_of(text, length)) return NULL; // (nearly always, and cheap)
  wgsl *s = wgsl_read(text, length);
  int list = 0, named = 0, there = 0;
  for (int32_t i = 0; i < s->resources; i++) {
    list |= s->resource[i].list;
    named |= s->resource[i].named;
  }
  for (int32_t i = 0; i < s->count; i++) there |= s->tokens[i].length == sizeof word - 1 && !memcmp(s->tokens[i].at, word, sizeof word - 1);
  // (One that couldn't be read to its end may have an array further on.)
  if (list || (there && (named || s->error[0]))) return s;
  wgsl_free(s);
  return NULL;
}

const char *vgpu_array_wrong(const wgsl *s, int32_t most) {
  static _Thread_local char why[256];
  if (s->error[0]) return s->error;
  for (int32_t i = 0; i < s->resources; i++) {
    const wgsl_resource *r = &s->resource[i];
    if (r->named) {
      snprintf(why, sizeof why, "%s: beside an array of textures its type must be written out: an alias isn't followed", r->name);
      return why;
    }
    if (!r->list) continue;
    if (r->kind != WGSL_TEXTURE) snprintf(why, sizeof why, "%s: only textures can be in an array", r->name);
    else if (r->list < 0) snprintf(why, sizeof why, "%s: an array of textures needs its length, as a number", r->name);
    else if (!most) snprintf(why, sizeof why, "%s: this graphics card has no arrays of textures", r->name);
    else if (r->list > most) snprintf(why, sizeof why, "%s: an array of %d textures, and this graphics card takes %d in one", r->name, r->list, most);
    else continue;
    return why;
  }
  return NULL;
}

// Which resources each of a pipeline's functions uses. (A function that isn't there uses nothing; the pipeline then says so.)
static void uses(const wgsl *s, const char *vertex, const char *fragment, uint8_t used[2][WGSL_MOST]) {
  wgsl_uses(s, vertex, strlen(vertex), fragment ? WGSL_VERTEX : WGSL_COMPUTE, used[0]);
  if (fragment && fragment[0]) wgsl_uses(s, fragment, strlen(fragment), WGSL_FRAGMENT, used[1]);
}

// One resource, as wgpu would describe it. 0: `error` says what no shader with an array can have.
static int describe(const wgsl_resource *r, WGPUBindGroupLayoutEntry *e, WGPUBindGroupLayoutEntryExtras *list, char *error, size_t size) {
  static const WGPUTextureViewDimension shapes[] = {WGPUTextureViewDimension_2D, WGPUTextureViewDimension_2DArray,
                                                    WGPUTextureViewDimension_Cube, WGPUTextureViewDimension_CubeArray};
  e->binding = (uint32_t)r->binding;
  switch (r->kind) {
    case WGSL_UNIFORM: e->buffer.type = WGPUBufferBindingType_Uniform; return 1;
    case WGSL_STORAGE:
      e->buffer.type = r->writes ? WGPUBufferBindingType_Storage : WGPUBufferBindingType_ReadOnlyStorage;
      return 1;
    case WGSL_SAMPLER: e->sampler.type = WGPUSamplerBindingType_Filtering; return 1;
    case WGSL_COMPARISON: e->sampler.type = WGPUSamplerBindingType_Comparison; return 1;
    case WGSL_TEXTURE:
      if (r->shape == WGSL_OTHER_SHAPE) break;
      e->texture.viewDimension = shapes[r->shape];
      e->texture.multisampled = r->many != 0;
      e->texture.sampleType = r->depth             ? WGPUTextureSampleType_Depth
                              : r->numbers == 'u' ? WGPUTextureSampleType_Uint
                              : r->numbers == 'i' ? WGPUTextureSampleType_Sint
                              : r->many           ? WGPUTextureSampleType_UnfilterableFloat
                                                  : WGPUTextureSampleType_Float;
      if (r->list) {
        *list = (WGPUBindGroupLayoutEntryExtras){.chain = {.sType = (WGPUSType)WGPUSType_BindGroupLayoutEntryExtras},
                                                 .count = (uint32_t)r->list};
        e->nextInChain = &list->chain;
      }
      return 1;
  }
  snprintf(error, size, "%s: a shader with an array of textures can't have such a texture beside it", r->name);
  return 0;
}

WGPUPipelineLayout vgpu_layout_new(const vgpu_functions *w, WGPUDevice d, const wgsl *s, const char *vertex, const char *fragment,
                                   char *error, size_t size) {
  uint8_t used[2][WGSL_MOST] = {{0}};
  WGPUShaderStage stage[2] = {fragment ? WGPUShaderStage_Vertex : WGPUShaderStage_Compute, WGPUShaderStage_Fragment};
  uses(s, vertex, fragment, used);
  WGPUBindGroupLayoutEntry e[MOST_GROUPS][MOST_BINDINGS];
  static const WGPUBindGroupLayoutEntry nothing;
  WGPUBindGroupLayoutEntryExtras lists[WGSL_MOST];
  size_t count[MOST_GROUPS] = {0};
  int32_t groups = 0, has[MOST_GROUPS] = {0};
  for (int32_t i = 0; i < s->resources; i++) {
    const wgsl_resource *r = &s->resource[i];
    if (r->list && r->group >= 0 && r->group < MOST_GROUPS && (used[0][i] || used[1][i])) has[r->group] = 1;
  }
  for (int32_t i = 0; i < s->resources; i++) {
    const wgsl_resource *r = &s->resource[i];
    if (!used[0][i] && !used[1][i]) continue;
    if (r->group < 0 || r->group >= MOST_GROUPS || r->binding < 0) {
      snprintf(error, size, "%s: a shader with an array of textures needs numbers for @group (0 to %d) and @binding", r->name, MOST_GROUPS - 1);
      return NULL;
    }
    if (count[r->group] == MOST_BINDINGS) {
      snprintf(error, size, "more than %d bindings in @group(%d)", MOST_BINDINGS, r->group);
      return NULL;
    }
    WGPUBindGroupLayoutEntry *into = &e[r->group][count[r->group]++];
    *into = nothing;
    if (!describe(r, into, &lists[i], error, size)) return NULL;
    // What is only read beside an array is for both functions, whoever reads it: so the group made for one pipeline fits every
    // other that uses the same there. (What is written can't be: not every vertex function may.)
    int both = fragment && has[r->group] && !r->writes;
    into->visibility = (used[0][i] || both ? stage[0] : 0) | (used[1][i] || both ? stage[1] : 0);
    if (r->group >= groups) groups = r->group + 1;
  }
  WGPUBindGroupLayout made[MOST_GROUPS] = {NULL};
  int whole = 1;
  for (int32_t g = 0; g < groups; g++) {
    made[g] = w->DeviceCreateBindGroupLayout(d, &(WGPUBindGroupLayoutDescriptor){.entryCount = count[g], .entries = e[g]});
    whole &= made[g] != NULL;
  }
  WGPUPipelineLayout all = whole ? w->DeviceCreatePipelineLayout(d, &(WGPUPipelineLayoutDescriptor){
                                       .bindGroupLayoutCount = (size_t)groups, .bindGroupLayouts = made}) : NULL;
  for (int32_t g = 0; g < groups; g++) if (made[g]) w->BindGroupLayoutRelease(made[g]);
  return all;
}

struct vgpu_arrays {
  int32_t count;
  struct { int32_t group, binding, length; } at[];
};
// Whether resource `i` is an array with something behind it, as every sampler of its group is.
static int must_be_full(const wgsl *s, uint8_t used[2][WGSL_MOST], int32_t i) {
  const wgsl_resource *r = &s->resource[i];
  if (!r->list || (!used[0][i] && !used[1][i])) return 0;
  for (int32_t k = 0; k < s->resources; k++) {
    const wgsl_resource *o = &s->resource[k];
    if ((!used[0][k] && !used[1][k]) || o->group != r->group) continue;
    if (o->binding > r->binding || o->kind == WGSL_SAMPLER || o->kind == WGSL_COMPARISON) return 1;
  }
  return 0;
}
vgpu_arrays *vgpu_arrays_of(const wgsl *s, const char *vertex, const char *fragment) {
  if (!s) return NULL;
  uint8_t used[2][WGSL_MOST] = {{0}};
  uses(s, vertex, fragment, used);
  int32_t count = 0;
  for (int32_t i = 0; i < s->resources; i++) count += must_be_full(s, used, i);
  if (!count) return NULL;
  vgpu_arrays *a = malloc(sizeof *a + (size_t)count * sizeof a->at[0]);
  a->count = 0;
  for (int32_t i = 0; i < s->resources; i++) {
    const wgsl_resource *r = &s->resource[i];
    if (!must_be_full(s, used, i)) continue;
    a->at[a->count].group = r->group;
    a->at[a->count].binding = r->binding;
    a->at[a->count++].length = r->list;
  }
  return a;
}
uint64_t vgpu_array_places(const vgpu_arrays *a, int32_t group, int32_t binding, uint64_t given) {
  for (int32_t i = 0; a && i < a->count; i++) {
    if (a->at[i].group != group || a->at[i].binding != binding) continue;
    return (uint64_t)a->at[i].length > given ? (uint64_t)a->at[i].length : given;
  }
  return given;
}
WGPUTextureView *vgpu_array_entry(WGPUBindGroupEntry *e, WGPUBindGroupEntryExtras *list, uint64_t places) {
  WGPUTextureView *views = malloc(places * sizeof *views);
  *list = (WGPUBindGroupEntryExtras){.chain = {.sType = (WGPUSType)WGPUSType_BindGroupEntryExtras},
                                     .textureViews = views, .textureViewCount = places};
  e->nextInChain = &list->chain;
  return views;
}
