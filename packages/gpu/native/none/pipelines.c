// Shaders, pipelines and bind groups of the GPU that isn't there: they must agree with each other.
#include "none.h"

WGPUShaderModule none_DeviceCreateShaderModule(WGPUDevice d, const WGPUShaderModuleDescriptor *p) {
  if (!none_alive(d)) return NULL;
  WGPUStringView code = ((const WGPUShaderSourceWGSL *)p->nextInChain)->code;
  wgsl *w = wgsl_read(code.data, code.length);
  if (w->error[0]) {
    none_report(d, w->error);
    wgsl_free(w);
    return NULL;
  }
  WGPUShaderModule m = none_object(sizeof *m, d);
  m->source = w;
  return m;
}
void none_ShaderModuleRelease(WGPUShaderModule m) {
  if (!last(m)) return;
  wgsl_free(m->source);
  free(m);
}
static void slots_release(slots *s) { if (last(s)) free(s); }
// Adds what an entry point uses. 0: it isn't there, which is reported.
static int add(WGPUDevice d, slots *s, WGPUShaderModule m, WGPUStringView name, int32_t stage) {
  size_t length = name.length == WGPU_STRLEN ? strlen(name.data) : name.length;
  uint8_t used[WGSL_MOST] = {0};
  if (!wgsl_uses(m->source, name.data, length, stage, used)) {
    none_refuse(d, "the shader has no %s function %.*s",
           stage == WGSL_VERTEX ? "@vertex" : stage == WGSL_FRAGMENT ? "@fragment" : "@compute", (int)length, name.data);
    return 0;
  }
  uint32_t textures = 0, listed = 0;
  for (int32_t i = 0; i < m->source->resources; i++) {
    if (!used[i]) continue;
    s->at[s->count++] = m->source->resource[i];
    const wgsl_resource *r = &m->source->resource[i];
    if (r->list) listed += (uint32_t)r->list;
    else textures += r->kind == WGSL_TEXTURE;
  }
  if (textures > d->textures) { // (in wgpu's words, which wgpu.c makes plain)
    none_refuse(d, "Too many bindings of type SampledTextures in a stage, limit is %u, count was %u.", d->textures, textures);
    return 0;
  }
  if (listed > d->in_array) {
    none_refuse(d, "Too many bindings of type BindingArrayElements in a stage, limit is %u, count was %u.", d->in_array, listed);
    return 0;
  }
  return 1;
}
// Of a pipeline whose layout isn't wgpu's own, it is asked for; what counts is still what the shader says.
WGPUBindGroupLayout none_DeviceCreateBindGroupLayout(WGPUDevice d, const WGPUBindGroupLayoutDescriptor *p) {
  int list = 0, uniform = 0;
  for (size_t i = 0; i < p->entryCount; i++) {
    list |= p->entries[i].nextInChain != NULL;
    uniform |= p->entries[i].buffer.type == WGPUBufferBindingType_Uniform;
  }
  if (list && uniform) none_refuse(d, "Bind groups may not contain both a binding array and a uniform buffer");
  return list && uniform ? NULL : none_object(sizeof(struct WGPUBindGroupLayoutImpl), d);
}
WGPUPipelineLayout none_DeviceCreatePipelineLayout(WGPUDevice d, const WGPUPipelineLayoutDescriptor *p) {
  (void)p;
  return none_object(sizeof(struct WGPUPipelineLayoutImpl), d);
}
void none_PipelineLayoutRelease(WGPUPipelineLayout l) { if (last(l)) free(l); }
static const char *target_wrong(const WGPUColorTargetState *t) {
  int32_t f = none_find(t->format);
  if (!none_formats[f].bytes || none_formats[f].depth) return "no colour format";
  if (t->blend && !none_formats[f].blends) return "a format that can't be blended";
  return NULL;
}
WGPURenderPipeline none_DeviceCreateRenderPipeline(WGPUDevice d, const WGPURenderPipelineDescriptor *p) {
  if (!none_alive(d)) return NULL;
  WGPURenderPipeline r = none_object(sizeof *r, d);
  r->slots = none_object(sizeof *r->slots, d);
  r->samples = p->multisample.count;
  int ok = add(d, r->slots, p->vertex.module, p->vertex.entryPoint, WGSL_VERTEX);
  if (ok && p->fragment) {
    ok = add(d, r->slots, p->fragment->module, p->fragment->entryPoint, WGSL_FRAGMENT);
    r->colors = (int32_t)p->fragment->targetCount;
    for (int32_t i = 0; ok && i < r->colors; i++) {
      const char *why = target_wrong(&p->fragment->targets[i]);
      r->color[i] = p->fragment->targets[i].format;
      if (why) { none_refuse(d, "target %d: %s: %s", i, why, FORMAT(r->color[i]).name); ok = 0; }
    }
  }
  const WGPUDepthStencilState *z = p->depthStencil;
  if (ok && z) {
    r->depth = z->format;
    int still = z->stencilFront.compare == WGPUCompareFunction_Always && z->stencilBack.compare == WGPUCompareFunction_Always;
    for (int i = 0; i < 2; i++) {
      const WGPUStencilFaceState *f = i ? &z->stencilBack : &z->stencilFront;
      still &= f->failOp == WGPUStencilOperation_Keep && f->depthFailOp == WGPUStencilOperation_Keep && f->passOp == WGPUStencilOperation_Keep;
    }
    if (!FORMAT(z->format).depth) { none_refuse(d, "%s is no depth format", FORMAT(z->format).name); ok = 0; }
    else if (!still && !FORMAT(z->format).stencil) { none_refuse(d, "%s has no stencil", FORMAT(z->format).name); ok = 0; }
  }
  if (ok && r->samples != 1 && r->samples != 4) { none_refuse(d, "%u samples: 1 or 4", r->samples); ok = 0; }
  if (ok && !r->colors && !z) { none_refuse(d, "a pipeline that draws into nothing"); ok = 0; }
  if (!ok) {
    slots_release(r->slots);
    free(r);
    return NULL;
  }
  none_say(NULL, "pipeline %s%s", p->vertex.entryPoint.data, none_name_of(p->label).text);
  return r;
}
void none_RenderPipelineRelease(WGPURenderPipeline p) {
  if (!last(p)) return;
  slots_release(p->slots);
  free(p);
}
WGPUComputePipeline none_DeviceCreateComputePipeline(WGPUDevice d, const WGPUComputePipelineDescriptor *p) {
  if (!none_alive(d)) return NULL;
  slots *s = none_object(sizeof *s, d);
  if (!add(d, s, p->compute.module, p->compute.entryPoint, WGSL_COMPUTE)) {
    slots_release(s);
    return NULL;
  }
  WGPUComputePipeline c = none_object(sizeof *c, d);
  c->slots = s;
  none_say(NULL, "pipeline %s%s", p->compute.entryPoint.data, none_name_of(p->label).text);
  return c;
}
void none_ComputePipelineRelease(WGPUComputePipeline p) {
  if (!last(p)) return;
  slots_release(p->slots);
  free(p);
}
static WGPUBindGroupLayout layout_of(WGPUDevice d, slots *s, uint32_t group) {
  if (!none_alive(d)) return NULL;
  WGPUBindGroupLayout l = none_object(sizeof *l, d);
  l->slots = keep(s);
  l->group = (int32_t)group;
  return l;
}
WGPUBindGroupLayout none_RenderPipelineGetBindGroupLayout(WGPURenderPipeline p, uint32_t group) {
  return layout_of(p->h.device, p->slots, group);
}
WGPUBindGroupLayout none_ComputePipelineGetBindGroupLayout(WGPUComputePipeline p, uint32_t group) {
  return layout_of(p->h.device, p->slots, group);
}
void none_BindGroupLayoutRelease(WGPUBindGroupLayout l) {
  if (!last(l)) return;
  slots_release(l->slots);
  free(l);
}
static int by_constant(const slots *s) {
  for (int32_t i = 0; i < s->count; i++) if (s->at[i].group < 0 || s->at[i].binding < 0) return 1;
  return 0;
}
static const WGPUBindGroupEntryExtras *list_of(const WGPUBindGroupEntry *e) { return (const WGPUBindGroupEntryExtras *)(const void *)e->nextInChain; }
// Why the resource can't be what the shader says it is, or NULL.
static const char *view_misfit(WGPUTextureView view, const wgsl_resource *r) {
  static const WGPUTextureViewDimension shapes[] = {WGPUTextureViewDimension_2D, WGPUTextureViewDimension_2DArray,
                                                    WGPUTextureViewDimension_Cube, WGPUTextureViewDimension_CubeArray, 0};
  WGPUTexture t = view->texture;
  if (!(t->usage & (r->kind == WGSL_TEXTURE ? WGPUTextureUsage_TextureBinding : WGPUTextureUsage_StorageBinding))) {
    return r->kind == WGSL_TEXTURE ? "the texture is not for TextureUse.Sampled" : "the texture is not for TextureUse.Storage";
  }
  if (view->dimension != shapes[r->shape]) return "the texture's shape is not the shader's";
  if ((t->samples > 1) != r->many) return "one of texture and shader has several samples, the other hasn't";
  if (r->depth && !FORMAT(t->format).depth) return "the shader has a depth texture there";
  return NULL;
}
static const char *misfit(const WGPUBindGroupEntry *e, const wgsl_resource *r) {
  switch (r->kind) {
    case WGSL_STORAGE:
    case WGSL_UNIFORM:
      if (!e->buffer) return "the shader has a buffer there";
      if (!(e->buffer->usage & (r->kind == WGSL_UNIFORM ? WGPUBufferUsage_Uniform : WGPUBufferUsage_Storage))) {
        return r->kind == WGSL_UNIFORM ? "the buffer is not for BufferUse.Uniform" : "the buffer is not for BufferUse.Storage";
      }
      if (e->offset % 256) return "the buffer's offset is no multiple of 256";
      if (!e->size || !fits(e->buffer, e->offset, e->size)) return "a part outside the buffer";
      return NULL;
    case WGSL_SAMPLER:
    case WGSL_COMPARISON:
      if (!e->sampler) return "the shader has a sampler there";
      if (e->sampler->compares != (r->kind == WGSL_COMPARISON)) return "one of sampler and shader compares, the other doesn't";
      return NULL;
  }
  if (e->textureView) return view_misfit(e->textureView, r); // (for an array too: a list of one)
  if (!r->list) return "the shader has a texture there";
  const WGPUBindGroupEntryExtras *list = list_of(e);
  if (!list) return "the shader has an array of textures there";
  if (list->textureViewCount > (size_t)r->list) return "more textures than the shader's array has";
  for (size_t i = 0; i < list->textureViewCount; i++) {
    const char *why = view_misfit(list->textureViews[i], r);
    if (why) return why;
  }
  return NULL;
}
static WGPUDevice owner(const WGPUBindGroupEntry *e) {
  return e->buffer ? e->buffer->h.device : e->sampler ? e->sampler->h.device : (e->textureView ? e->textureView : *list_of(e)->textureViews)->h.device;
}
WGPUBindGroup none_DeviceCreateBindGroup(WGPUDevice d, const WGPUBindGroupDescriptor *p) {
  if (!none_alive(d) || !p->layout) return NULL;
  slots *s = p->layout->slots;
  int32_t group = p->layout->group;
  if (p->layout->h.device != d) { none_refuse(d, "the pipeline is another device's"); return NULL; }
  for (size_t k = 0; k < p->entryCount; k++) {
    const WGPUBindGroupEntry *e = &p->entries[k];
    if (owner(e) != d) { none_refuse(d, "@binding(%u) is another device's", e->binding); return NULL; }
    const char *why = by_constant(s) ? NULL : "what draws or computes with the pipeline doesn't use it";
    for (int32_t i = 0; i < s->count; i++) {
      if (s->at[i].group == group && s->at[i].binding == (int32_t)e->binding && !(why = misfit(e, &s->at[i]))) break;
    }
    if (why) { none_refuse(d, "@group(%d) @binding(%u): %s", group, e->binding, why); return NULL; }
  }
  for (int32_t i = 0; i < s->count; i++) {
    int given = s->at[i].group != group || s->at[i].binding < 0;
    for (size_t k = 0; k < p->entryCount; k++) given |= p->entries[k].binding == (uint32_t)s->at[i].binding;
    if (!given) {
      none_refuse(d, "@group(%d) @binding(%d), %s, is missing", group, s->at[i].binding, s->at[i].name);
      return NULL;
    }
  }
  WGPUBindGroup g = none_object(sizeof *g, d);
  g->slots = keep(s);
  g->group = group;
  for (size_t k = 0; k < p->entryCount; k++) { // MOST_BINDINGS at most: wgpu.c
    const WGPUBindGroupEntry *e = &p->entries[k];
    g->holds[g->count].buffer = e->buffer ? keep(e->buffer) : NULL;
    g->holds[g->count].view = e->textureView ? keep(e->textureView) : NULL;
    if (list_of(e)) {
      size_t many = g->holds[g->count].many = list_of(e)->textureViewCount;
      g->holds[g->count].list = malloc(many * sizeof(WGPUTextureView));
      for (size_t i = 0; i < many; i++) g->holds[g->count].list[i] = keep(list_of(e)->textureViews[i]);
    }
    g->count++;
  }
  return g;
}
void none_BindGroupRelease(WGPUBindGroup g) {
  if (!last(g)) return;
  slots_release(g->slots);
  for (int32_t i = 0; i < g->count; i++) {
    if (g->holds[i].buffer) none_BufferRelease(g->holds[i].buffer);
    if (g->holds[i].view) none_TextureViewRelease(g->holds[i].view);
    for (size_t k = 0; k < g->holds[i].many; k++) none_TextureViewRelease(g->holds[i].list[k]);
    free(g->holds[i].list);
  }
  free(g);
}
