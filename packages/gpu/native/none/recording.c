// What is recorded for the GPU that isn't there: copies and passes, and what they need.
#include "none.h"

WGPUCommandEncoder none_DeviceCreateCommandEncoder(WGPUDevice d, const WGPUCommandEncoderDescriptor *p) {
  (void)p;
  none_alive(d);
  return none_object(sizeof(struct WGPUCommandEncoderImpl), d);
}
void none_CommandEncoderRelease(WGPUCommandEncoder e) {
  if (!last(e)) return;
  for (int32_t i = 0; i < e->count; i++) none_TextureViewRelease(e->draws[i]);
  free(e->draws);
  free(e->calls.at);
  free(e);
}
WGPUCommandBuffer none_CommandEncoderFinish(WGPUCommandEncoder e, const WGPUCommandBufferDescriptor *p) {
  (void)p;
  WGPUCommandBuffer c = none_object(sizeof *c, e->h.device);
  if (!none_alive(e->h.device)) return c;
  if (e->error[0]) {
    none_report(e->h.device, e->error);
    return c;
  }
  c->calls = e->calls;
  e->calls = (text){0};
  return c;
}
void none_CommandBufferRelease(WGPUCommandBuffer c) {
  if (!last(c)) return;
  free(c->calls.at);
  free(c);
}
void none_QueueSubmit(WGPUQueue q, size_t count, const WGPUCommandBuffer *all) {
  if (!none_alive(q->h.device)) return;
  if (!count) { // of what was only written
    none_say(NULL, "send");
    return;
  }
  for (size_t i = 0; i < count; i++) if (all[i]->calls.length) none_record(all[i]->calls.at, all[i]->calls.length);
  none_say(NULL, "submit");
}
void none_CommandEncoderCopyBufferToBuffer(WGPUCommandEncoder e, WGPUBuffer from, uint64_t at, WGPUBuffer to,
                                                  uint64_t offset, uint64_t size) {
  WGPUDevice d = e->h.device;
  if (from->h.device != d || to->h.device != d) none_spoil(e, "the buffer is another device's");
  else if (!(from->usage & WGPUBufferUsage_CopySrc)) none_spoil(e, "the buffer is not for BufferUse.Read");
  else if (!fits(from, at, size) || !fits(to, offset, size)) none_spoil(e, "a copy of a part outside the buffer");
  else none_say(e, "copy buffer %llu+%llu", (unsigned long long)at, (unsigned long long)size);
}
void none_CommandEncoderCopyTextureToBuffer(WGPUCommandEncoder e, const WGPUTexelCopyTextureInfo *from,
                                                   const WGPUTexelCopyBufferInfo *to, const WGPUExtent3D *s) {
  (void)to; // wgpu.c's own, of the right size
  const char *why = none_part(e->h.device, from, s, WGPUTextureUsage_CopySrc);
  if (why) none_spoil(e, "%s", why);
  else none_say(e, "copy texture %ux%u", s->width, s->height);
}
void none_CommandEncoderCopyTextureToTexture(WGPUCommandEncoder e, const WGPUTexelCopyTextureInfo *from,
                                                    const WGPUTexelCopyTextureInfo *to, const WGPUExtent3D *s) {
  const char *why = none_part(e->h.device, from, s, WGPUTextureUsage_CopySrc);
  if (!why) why = none_part(e->h.device, to, s, WGPUTextureUsage_CopyDst);
  if (!why && from->texture->format != to->texture->format) why = "a copy between two formats";
  if (why) none_spoil(e, "%s", why);
  else none_say(e, "copy texture %ux%u", s->width, s->height);
}

// What a pass draws into must be of one size and number of samples.
static void attach(WGPURenderPassEncoder p, WGPUTextureView v, int32_t depth) {
  WGPUCommandEncoder e = p->encoder;
  if (!v || v->h.device != e->h.device) { none_spoil(e, "a pass on another device's texture"); return; }
  if (e->count == e->room) {
    e->room = e->room ? e->room * 2 : 16;
    e->draws = realloc(e->draws, (size_t)e->room * sizeof *e->draws);
  }
  e->draws[e->count++] = keep(v);
  WGPUTexture t = v->texture;
  uint32_t w = at_level(t->width, v->mip), h = at_level(t->height, v->mip);
  if (!(t->usage & WGPUTextureUsage_RenderAttachment)) none_spoil(e, "a pass on a texture that is not for TextureUse.Target");
  else if (FORMAT(t->format).depth != depth) none_spoil(e, "a pass with %s as its %s", FORMAT(t->format).name, depth ? "depth" : "colour");
  else if (v->mips != 1 || v->layers != 1) none_spoil(e, "a pass on several levels or layers");
  else if (p->width && (w != p->width || h != p->height)) none_spoil(e, "a pass on %ux%u and %ux%u", p->width, p->height, w, h);
  else if (p->samples && t->samples != p->samples) none_spoil(e, "a pass on %u and %u samples", p->samples, t->samples);
  p->width = w;
  p->height = h;
  p->samples = t->samples;
}
WGPURenderPassEncoder none_CommandEncoderBeginRenderPass(WGPUCommandEncoder e, const WGPURenderPassDescriptor *d) {
  WGPURenderPassEncoder p = none_object(sizeof *p, e->h.device);
  p->encoder = keep(e);
  p->colors = (int32_t)d->colorAttachmentCount;
  for (int32_t i = 0; i < p->colors; i++) {
    const WGPURenderPassColorAttachment *c = &d->colorAttachments[i];
    attach(p, c->view, 0);
    if (!c->view) continue;
    WGPUTexture t = c->view->texture;
    p->color[i] = t->format;
    if (!c->resolveTarget) continue;
    WGPUTexture r = c->resolveTarget->texture;
    if (t->samples != 4 || r->samples != 1) none_spoil(e, "only 4 samples are resolved, to 1");
    else if (r->format != t->format || at_level(r->width, c->resolveTarget->mip) != p->width || at_level(r->height, c->resolveTarget->mip) != p->height) none_spoil(e, "resolved into another format or size");
    else if (!(r->usage & WGPUTextureUsage_RenderAttachment)) none_spoil(e, "resolved into a texture that is not for TextureUse.Target");
  }
  if (d->depthStencilAttachment) {
    attach(p, d->depthStencilAttachment->view, 1);
    if (d->depthStencilAttachment->view) p->depth = d->depthStencilAttachment->view->texture->format;
  }
  if (!p->colors && !d->depthStencilAttachment) none_spoil(e, "a pass that draws into nothing");
  const WGPURenderPassDepthStencilAttachment *z = d->depthStencilAttachment;
  int stencil = z && z->view && FORMAT(z->view->texture->format).stencil;
  int dropped = z && z->depthStoreOp == WGPUStoreOp_Discard && (!stencil || z->stencilStoreOp == WGPUStoreOp_Discard);
  none_say(e, "pass %ux%u%s%s", p->width, p->height, none_name_of(d->label).text, dropped ? ", depth dropped" : "");
  return p;
}
void none_RenderPassEncoderSetPipeline(WGPURenderPassEncoder p, WGPURenderPipeline pipeline) {
  WGPUCommandEncoder e = p->encoder;
  int same = pipeline->colors == p->colors && pipeline->depth == p->depth && pipeline->samples == p->samples;
  for (int32_t i = 0; same && i < p->colors; i++) same = pipeline->color[i] == p->color[i];
  if (pipeline->h.device != e->h.device) none_spoil(e, "the pipeline is another device's");
  else if (!same) none_spoil(e, "the pipeline's formats or samples are not the pass's: colour %s and %s, depth %s and %s, samples %u and %u",
                        FORMAT(pipeline->color[0]).name, FORMAT(p->color[0]).name, FORMAT(pipeline->depth).name,
                        FORMAT(p->depth).name, pipeline->samples, p->samples);
  none_RenderPipelineRelease(p->pipeline);
  p->pipeline = keep(pipeline);
  none_say(e, "use pipeline");
}
static void set_group(WGPUCommandEncoder e, WGPUBindGroup *groups, uint32_t i, WGPUBindGroup g) {
  if (i >= MOST_GROUPS) { none_spoil(e, "@group(%u): at most %d", i, MOST_GROUPS); return; }
  if (g->h.device != e->h.device) none_spoil(e, "the bindings are another device's");
  none_BindGroupRelease(groups[i]);
  groups[i] = keep(g);
  none_say(e, "bind %u", i);
}
void none_RenderPassEncoderSetBindGroup(WGPURenderPassEncoder p, uint32_t i, WGPUBindGroup g, size_t n, const uint32_t *offsets) {
  (void)n; (void)offsets;
  set_group(p->encoder, p->group, i, g);
}
// Whether all of group `g` that `a` uses is in `b` too, just so.
static int within(const slots *a, const slots *b, int32_t g) {
  for (int32_t i = 0; i < a->count; i++) {
    const wgsl_resource *x = &a->at[i];
    int found = x->group != g;
    for (int32_t k = 0; k < b->count && !found; k++) {
      const wgsl_resource *y = &b->at[k];
      found = y->group == g && y->binding == x->binding && y->kind == x->kind && y->shape == x->shape && y->depth == x->depth &&
              y->many == x->many && y->list == x->list && y->numbers == x->numbers && y->writes == x->writes;
    }
    if (!found) return 0;
  }
  return 1;
}
// Bindings are for the pipeline they were made for. But a group with an array has a layout of ours (layouts.c), and fits all
// pipelines that use the same there.
static int fits_group(const slots *made, const slots *s, int32_t g) {
  int list = made == s;
  for (int32_t i = 0; i < made->count; i++) list |= made->at[i].group == g && made->at[i].list;
  return list && (made == s || (within(made, s, g) && within(s, made, g)));
}
// Whether everything the shader uses is bound, by the pipeline's own bindings.
static void bound(WGPUCommandEncoder e, const slots *s, WGPUBindGroup *groups) {
  for (int32_t i = 0; i < s->count; i++) {
    int32_t g = s->at[i].group;
    if (g < 0) continue;
    if (g >= MOST_GROUPS || !groups[g]) { none_spoil(e, "nothing is bound to @group(%d)", g); return; }
    if (groups[g]->group != g || !fits_group(groups[g]->slots, s, g)) { none_spoil(e, "@group(%d) has another pipeline's or group's bindings", g); return; }
  }
}
static void ready(WGPURenderPassEncoder p) {
  if (p->pipeline) bound(p->encoder, p->pipeline->slots, p->group);
  else none_spoil(p->encoder, "drawing without a pipeline");
}
void none_RenderPassEncoderSetScissorRect(WGPURenderPassEncoder p, uint32_t x, uint32_t y, uint32_t w, uint32_t h) {
  if ((uint64_t)x + w > p->width || (uint64_t)y + h > p->height) none_spoil(p->encoder, "a scissor of %ux%u at %u,%u in a pass of %ux%u", w, h, x, y, p->width, p->height);
  none_say(p->encoder, "scissor %u,%u %ux%u", x, y, w, h);
}
void none_RenderPassEncoderSetViewport(WGPURenderPassEncoder p, float x, float y, float w, float h, float near, float far) {
  if (!(w >= 0 && h >= 0 && w <= MOST_SIDE && h <= MOST_SIDE && near >= 0 && far <= 1 && near <= far)) {
    none_spoil(p->encoder, "a viewport of %gx%g, depths %g to %g", w, h, near, far);
  }
  none_say(p->encoder, "viewport %g,%g %gx%g", x, y, w, h);
}
void none_RenderPassEncoderSetStencilReference(WGPURenderPassEncoder p, uint32_t r) { none_say(p->encoder, "stencil %u", r); }
void none_RenderPassEncoderSetIndexBuffer(WGPURenderPassEncoder p, WGPUBuffer b, WGPUIndexFormat f, uint64_t offset, uint64_t size) {
  if (b->h.device != p->encoder->h.device) none_spoil(p->encoder, "the buffer is another device's");
  else if (!(b->usage & WGPUBufferUsage_Index)) none_spoil(p->encoder, "the buffer is not for BufferUse.Index");
  else if (!fits(b, offset, size)) none_spoil(p->encoder, "a part outside the buffer");
  p->indices = size / (f == WGPUIndexFormat_Uint32 ? 4 : 2);
  none_say(p->encoder, "indices");
}
void none_RenderPassEncoderDraw(WGPURenderPassEncoder p, uint32_t n, uint32_t instances, uint32_t first, uint32_t from) {
  ready(p);
  none_say(p->encoder, "draw %u %u %u %u", n, instances, first, from);
}
void none_RenderPassEncoderDrawIndexed(WGPURenderPassEncoder p, uint32_t n, uint32_t instances, uint32_t first, int32_t base, uint32_t from) {
  ready(p);
  if ((uint64_t)first + n > p->indices) none_spoil(p->encoder, "%u indices from %u of %llu", n, first, (unsigned long long)p->indices);
  none_say(p->encoder, "draw indexed %u %u %u %d %u", n, instances, first, base, from);
}
// Of numbers that lie in a buffer nothing is known here but where they are.
static void indirect(WGPUCommandEncoder e, WGPUBuffer b, uint64_t offset, uint64_t size) {
  if (b->h.device != e->h.device) none_spoil(e, "the buffer is another device's");
  else if (!(b->usage & WGPUBufferUsage_Indirect)) none_spoil(e, "the buffer is not for BufferUse.Indirect");
  else if (offset % 4 || !fits(b, offset, size)) none_spoil(e, "no numbers for a call at byte %llu", (unsigned long long)offset);
}
void none_RenderPassEncoderDrawIndexedIndirect(WGPURenderPassEncoder p, WGPUBuffer b, uint64_t offset) {
  ready(p);
  if (!p->indices) none_spoil(p->encoder, "drawing by indices without any");
  indirect(p->encoder, b, offset, 20);
  none_say(p->encoder, "draw indexed by buffer %llu", (unsigned long long)offset);
}
void none_RenderPassEncoderEnd(WGPURenderPassEncoder p) { none_say(p->encoder, "end"); }
static void groups_release(WGPUBindGroup *groups) {
  for (int i = 0; i < MOST_GROUPS; i++) none_BindGroupRelease(groups[i]);
}
void none_RenderPassEncoderRelease(WGPURenderPassEncoder p) {
  if (!last(p)) return;
  none_RenderPipelineRelease(p->pipeline);
  groups_release(p->group);
  none_CommandEncoderRelease(p->encoder);
  free(p);
}
WGPUComputePassEncoder none_CommandEncoderBeginComputePass(WGPUCommandEncoder e, const WGPUComputePassDescriptor *d) {
  WGPUComputePassEncoder p = none_object(sizeof *p, e->h.device);
  p->encoder = keep(e);
  none_say(e, "compute%s", none_name_of(d->label).text);
  return p;
}
void none_ComputePassEncoderSetPipeline(WGPUComputePassEncoder p, WGPUComputePipeline pipeline) {
  if (pipeline->h.device != p->encoder->h.device) none_spoil(p->encoder, "the pipeline is another device's");
  none_ComputePipelineRelease(p->pipeline);
  p->pipeline = keep(pipeline);
  none_say(p->encoder, "use pipeline");
}
void none_ComputePassEncoderSetBindGroup(WGPUComputePassEncoder p, uint32_t i, WGPUBindGroup g, size_t n, const uint32_t *offsets) {
  (void)n; (void)offsets;
  set_group(p->encoder, p->group, i, g);
}
static void ready_to_compute(WGPUComputePassEncoder p) {
  if (p->pipeline) bound(p->encoder, p->pipeline->slots, p->group);
  else none_spoil(p->encoder, "computing without a pipeline");
}
void none_ComputePassEncoderDispatchWorkgroups(WGPUComputePassEncoder p, uint32_t x, uint32_t y, uint32_t z) {
  ready_to_compute(p);
  if (x > 65535 || y > 65535 || z > 65535) none_spoil(p->encoder, "%ux%ux%u workgroups: at most 65535 each way", x, y, z);
  none_say(p->encoder, "dispatch %u %u %u", x, y, z);
}
void none_ComputePassEncoderDispatchWorkgroupsIndirect(WGPUComputePassEncoder p, WGPUBuffer b, uint64_t offset) {
  ready_to_compute(p);
  indirect(p->encoder, b, offset, 12);
  none_say(p->encoder, "dispatch by buffer %llu", (unsigned long long)offset);
}
void none_ComputePassEncoderEnd(WGPUComputePassEncoder p) { none_say(p->encoder, "end"); }
void none_ComputePassEncoderRelease(WGPUComputePassEncoder p) {
  if (!last(p)) return;
  none_ComputePipelineRelease(p->pipeline);
  groups_release(p->group);
  none_CommandEncoderRelease(p->encoder);
  free(p);
}
