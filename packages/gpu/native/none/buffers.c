// Buffers of the GPU that isn't there: their sizes, and the refusal to read them.
#include "none.h"

WGPUBuffer none_DeviceCreateBuffer(WGPUDevice d, const WGPUBufferDescriptor *p) {
  if (!none_alive(d)) return NULL;
  if (p->size > MOST_BUFFER) {
    none_refuse(d, "a buffer of %llu bytes, at most %d", (unsigned long long)p->size, MOST_BUFFER);
    return NULL;
  }
  WGPUBuffer b = none_object(sizeof *b, d);
  b->size = p->size;
  b->usage = p->usage;
  none_live += (int64_t)b->size;
  if (!(p->usage & WGPUBufferUsage_MapRead)) none_say(NULL, "buffer %llu%s", (unsigned long long)p->size, none_name_of(p->label).text);
  return b;
}
void none_QueueWriteBuffer(WGPUQueue q, WGPUBuffer b, uint64_t offset, const void *data, size_t size) {
  (void)data;
  WGPUDevice d = q->h.device;
  if (!none_alive(d)) return;
  if (b->h.device != d) none_refuse(d, "the buffer is another device's");
  else if (offset % 4 || size % 4) none_refuse(d, "a write of %zu bytes at %llu: not multiples of 4", size, (unsigned long long)offset);
  else if (!fits(b, offset, size)) none_refuse(d, "a write of %zu bytes at %llu of a buffer of %llu", size, (unsigned long long)offset, (unsigned long long)b->size);
  else none_say(NULL, "write buffer %llu+%zu", (unsigned long long)offset, size);
}
// Tells who asked for the contents that there are none, or that it was called off.
static void answer(WGPUBuffer b, WGPUMapAsyncStatus status, const char *why) {
  WGPUBufferMapCallbackInfo c = b->on_map;
  for (WGPUBuffer *at = &b->h.device->mapping; *at; at = &(*at)->next) {
    if (*at == b) { *at = b->next; break; }
  }
  b->on_map = (WGPUBufferMapCallbackInfo){0};
  c.callback(status, view(why), c.userdata1, c.userdata2);
  none_BufferRelease(b); // the list's
}
WGPUFuture none_BufferMapAsync(WGPUBuffer b, WGPUMapMode mode, size_t offset, size_t size, WGPUBufferMapCallbackInfo c) {
  (void)mode; (void)offset; (void)size;
  if (!none_alive(b->h.device)) return (WGPUFuture){0};
  b->on_map = c;
  // Who asked may let go of it before the answer, which a lost device gives late.
  keep(b);
  b->next = b->h.device->mapping;
  b->h.device->mapping = b;
  return (WGPUFuture){0};
}
WGPUBool none_DevicePoll(WGPUDevice d, WGPUBool wait, const WGPUSubmissionIndex *i) {
  (void)wait; (void)i;
  while (d->mapping) answer(d->mapping, WGPUMapAsyncStatus_Error, "VELVET_GPU=none draws nothing and keeps nothing");
  return 1;
}
const void *none_BufferGetConstMappedRange(WGPUBuffer b, size_t offset, size_t size) {
  (void)b; (void)offset; (void)size;
  return NULL; // never mapped
}
void none_BufferUnmap(WGPUBuffer b) {
  // A lost device answers only when it is asked again.
  if (b->on_map.callback && !b->h.device->destroyed) answer(b, WGPUMapAsyncStatus_Aborted, "called off");
}
void none_BufferRelease(WGPUBuffer b) {
  if (!last(b)) return;
  none_live -= (int64_t)b->size;
  free(b);
}
