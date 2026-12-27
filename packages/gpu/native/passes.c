// What a pass is told in numbers alone: where it draws, how much, and how much is computed. Beginning and ending one, and what is
// bound in it, is in wgpu.c.
#include "gpu.h"

#include "passes.h"

void vgpu_pass_viewport(double x, double y, double width, double height, double near, double far) {
  vgpu_opened o = vgpu_now();
  if (!o.pass) return;
  o.w->RenderPassEncoderSetViewport(o.pass, (float)x, (float)y, (float)width, (float)height, (float)near, (float)far);
}
void vgpu_pass_stencil(uint32_t reference) {
  vgpu_opened o = vgpu_now();
  if (o.pass) o.w->RenderPassEncoderSetStencilReference(o.pass, reference);
}
void vgpu_pass_draw(int32_t vertices, int32_t instances, int32_t first_vertex, int32_t first_instance) {
  vgpu_opened o = vgpu_now();
  if (!o.pass) return;
  o.w->RenderPassEncoderDraw(o.pass, (uint32_t)vertices, (uint32_t)instances, (uint32_t)first_vertex, (uint32_t)first_instance);
}
void vgpu_pass_draw_indexed(int32_t indices, int32_t instances, int32_t first_index, int32_t base_vertex,
                            int32_t first_instance) {
  vgpu_opened o = vgpu_now();
  if (!o.pass) return;
  o.w->RenderPassEncoderDrawIndexed(o.pass, (uint32_t)indices, (uint32_t)instances, (uint32_t)first_index, base_vertex,
                                    (uint32_t)first_instance);
}
void vgpu_pass_draw_indexed_indirect(vgpu_buffer *b, int64_t offset) {
  vgpu_opened o = vgpu_now();
  if (!o.pass) return;
  WGPUBuffer buffer = vgpu_good(b);
  if (buffer) o.w->RenderPassEncoderDrawIndexedIndirect(o.pass, buffer, (uint64_t)offset);
}
void vgpu_compute_dispatch(int32_t x, int32_t y, int32_t z) {
  vgpu_opened o = vgpu_now();
  if (o.compute) o.w->ComputePassEncoderDispatchWorkgroups(o.compute, (uint32_t)x, (uint32_t)y, (uint32_t)z);
}
void vgpu_compute_dispatch_indirect(vgpu_buffer *b, int64_t offset) {
  vgpu_opened o = vgpu_now();
  if (!o.compute) return;
  WGPUBuffer buffer = vgpu_good(b);
  if (buffer) o.w->ComputePassEncoderDispatchWorkgroupsIndirect(o.compute, buffer, (uint64_t)offset);
}
