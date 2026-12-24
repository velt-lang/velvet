// What the GPU that isn't there is told, written down (`vgpu_none_calls`), and what is wrong with it; its objects' memory.
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>

#include "none.h"

_Atomic int64_t none_live; // bytes of buffers and textures
static text calls;           // under `writing`: pipelines are made on any thread
static pthread_mutex_t writing = PTHREAD_MUTEX_INITIALIZER;

static void append(text *t, const char *s, size_t n) {
  if (t->length + n + 1 > t->room) {
    t->room = (t->length + n + 1) * 2;
    t->at = realloc(t->at, t->room);
  }
  memcpy(t->at + t->length, s, n);
  t->length += n;
  t->at[t->length] = 0;
}
void none_record(const char *s, size_t n) {
  pthread_mutex_lock(&writing);
  if (calls.length + n > MOST_CALLS) { // nobody asks: the older half goes
    char *half = strchr(calls.at + calls.length / 2, '\n');
    size_t from = half ? (size_t)(half + 1 - calls.at) : calls.length;
    memmove(calls.at, calls.at + from, calls.length - from + 1);
    calls.length -= from;
  }
  append(&calls, s, n);
  pthread_mutex_unlock(&writing);
}
void none_say(WGPUCommandEncoder e, const char *format, ...) {
  char line[256];
  va_list list;
  va_start(list, format);
  int n = vsnprintf(line, sizeof line - 1, format, list);
  va_end(list);
  if (n > (int)sizeof line - 2) n = sizeof line - 2;
  line[n++] = '\n';
  if (e) append(&e->calls, line, (size_t)n);
  else none_record(line, (size_t)n);
}
const char *vgpu_none_calls(void) {
  static text given;
  pthread_mutex_lock(&writing);
  free(given.at);
  given = calls;
  calls = (text){0};
  pthread_mutex_unlock(&writing);
  return given.at ? given.at : "";
}
int64_t vgpu_none_memory(void) { return none_live; }

named none_name_of(WGPUStringView label) {
  named n = {""};
  size_t length = !label.data ? 0 : label.length == WGPU_STRLEN ? strlen(label.data) : label.length;
  if (length) snprintf(n.text, sizeof n.text, " %.*s", (int)length, label.data);
  return n;
}
void none_report(WGPUDevice d, const char *message) {
  d->on_error.callback(&d, WGPUErrorType_Validation, view(message), d->on_error.userdata1, d->on_error.userdata2);
}
void none_refuse(WGPUDevice d, const char *format, ...) {
  char message[1024];
  va_list list;
  va_start(list, format);
  vsnprintf(message, sizeof message, format, list);
  va_end(list);
  none_report(d, message);
}
void none_spoil(WGPUCommandEncoder e, const char *format, ...) {
  if (e->error[0]) return;
  va_list list;
  va_start(list, format);
  vsnprintf(e->error, sizeof e->error, format, list);
  va_end(list);
}
int none_alive(WGPUDevice d) {
  if (!d->destroyed) return 1;
  d->on_lost.callback(&d, WGPUDeviceLostReason_Destroyed, view("it was destroyed"), d->on_lost.userdata1,
                      d->on_lost.userdata2);
  return 0;
}
void *none_object(size_t size, WGPUDevice d) {
  head *h = calloc(1, size);
  h->refs = 1;
  h->device = d;
  return h;
}
