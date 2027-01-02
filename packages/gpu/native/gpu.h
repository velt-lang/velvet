// The GPU API's C side: WebGPU's shape, narrowed to what velvet uses, with no WebGPU type in it, so
// another backend (Dawn, Metal itself) can take wgpu-native's place behind it. Vertex data is read
// from storage buffers, so a pipeline declares no vertex layout.
//
// One device per process. Everything belongs to the thread that called `vgpu_open`, but for `vgpu_job_run`.
// A function that fails gives NULL (or a non-zero status), and `vgpu_error` its reason.
#ifndef VGPU_H
#define VGPU_H

#include <stddef.h>
#include <stdint.h>

typedef struct vgpu_buffer vgpu_buffer;
typedef struct vgpu_texture vgpu_texture;
typedef struct vgpu_sampler vgpu_sampler;
typedef struct vgpu_shader vgpu_shader;
typedef struct vgpu_pipeline vgpu_pipeline;
typedef struct vgpu_bindings vgpu_bindings;
typedef struct vgpu_surface vgpu_surface;
typedef struct vgpu_job vgpu_job;
typedef struct vgpu_read vgpu_read;

enum { VGPU_BUFFER_STORAGE = 1, VGPU_BUFFER_UNIFORM = 2, VGPU_BUFFER_INDEX = 4, VGPU_BUFFER_READ = 8,
       VGPU_BUFFER_INDIRECT = 16 };
enum { VGPU_TEXTURE_SAMPLED = 1, VGPU_TEXTURE_TARGET = 2, VGPU_TEXTURE_STORAGE = 4, VGPU_TEXTURE_READ = 8 };
enum { VGPU_FORMAT_NONE = 0, VGPU_FORMAT_BGRA8 = 1, VGPU_FORMAT_RGBA8 = 2, VGPU_FORMAT_R8 = 3,
       VGPU_FORMAT_RGBA16F = 4, VGPU_FORMAT_DEPTH32F = 5, VGPU_FORMAT_BGRA8_SRGB = 6, VGPU_FORMAT_RGBA8_SRGB = 7,
       VGPU_FORMAT_R16F = 8, VGPU_FORMAT_RG16F = 9, VGPU_FORMAT_R32F = 10, VGPU_FORMAT_RG32F = 11,
       VGPU_FORMAT_RGBA32F = 12, VGPU_FORMAT_DEPTH24_STENCIL8 = 13 };
// How a shader sees a texture: texture_2d, texture_2d_array, texture_cube (texture_cube_array with 12 layers or more).
enum { VGPU_SHAPE_FLAT = 0, VGPU_SHAPE_ARRAY = 1, VGPU_SHAPE_CUBE = 2 };
enum { VGPU_BLEND_NONE = 0, VGPU_BLEND_PREMULTIPLIED = 1, VGPU_BLEND_ADD = 2,
       VGPU_BLEND_MULTIPLY = 3, VGPU_BLEND_OVER_MAX = 4, VGPU_BLEND_ADD_MAX = 5 };
enum { VGPU_COMPARE_ALWAYS = 0, VGPU_COMPARE_LESS = 1, VGPU_COMPARE_LESS_EQUAL = 2, VGPU_COMPARE_GREATER = 3,
       VGPU_COMPARE_GREATER_EQUAL = 4, VGPU_COMPARE_EQUAL = 5, VGPU_COMPARE_NOT_EQUAL = 6, VGPU_COMPARE_NEVER = 7 };
enum { VGPU_STENCIL_KEEP = 0, VGPU_STENCIL_ZERO = 1, VGPU_STENCIL_REPLACE = 2, VGPU_STENCIL_INVERT = 3,
       VGPU_STENCIL_INCREMENT = 4, VGPU_STENCIL_DECREMENT = 5, VGPU_STENCIL_INCREMENT_WRAP = 6,
       VGPU_STENCIL_DECREMENT_WRAP = 7 };
enum { VGPU_CULL_NONE = 0, VGPU_CULL_BACK = 1, VGPU_CULL_FRONT = 2 };
// VGPU_BIND_TEXTURES: for a `binding_array<…, N>` of textures, N a number. `resource` is a `vgpu_texture *const *`, read during
// the call only (the list may go afterwards), `size` how many, `offset` 0. Fewer than N are allowed, and what a shader reads
// beyond them is undefined; a VGPU_BIND_TEXTURE there is a list of one. None may be NULL or freed. The bindings hold the
// textures, as they hold a single one.
// All N are filled where the group has a sampler, or anything with a higher @binding, and that costs time at each bind (0.1 ms for a
// thousand): what else a shader reads is better put before a large array, and samplers in another group.
enum { VGPU_BIND_BUFFER = 0, VGPU_BIND_TEXTURE = 1, VGPU_BIND_SAMPLER = 2, VGPU_BIND_TEXTURES = 3 };

typedef struct vgpu_target {
  int32_t format, blend;
  int32_t write;         // 0: the pipeline leaves this target as it is
} vgpu_target;

typedef struct vgpu_stencil {
  int32_t compare, fail, depth_fail, pass; // VGPU_COMPARE_*, then VGPU_STENCIL_*
} vgpu_stencil;

typedef struct vgpu_pipeline_desc {
  int32_t color_format;  // VGPU_FORMAT_NONE: depth only
  int32_t blend;
  int32_t depth_format;  // VGPU_FORMAT_NONE: no depth
  int32_t depth_compare;
  int32_t depth_write;
  int32_t cull;
  int32_t strip;         // 1: a triangle strip, 0: a triangle list
  int32_t samples;       // 1 or 4
  vgpu_stencil front, back; // all 0: the stencil is neither looked at nor changed
  uint32_t stencil_read, stencil_write; // masks
  int32_t depth_bias;
  float depth_bias_slope;
} vgpu_pipeline_desc;

typedef struct vgpu_binding {
  int32_t slot;
  int32_t kind;          // VGPU_BIND_*: what `resource` is
  void *resource;
  uint64_t offset;       // a buffer's range; size 0: to its end
  uint64_t size;
} vgpu_binding;

typedef struct vgpu_pass_desc {
  vgpu_texture *color;   // NULL: depth only
  vgpu_texture *resolve; // where a multisampled `color` goes, or NULL
  vgpu_texture *depth;   // or NULL
  int32_t clear;         // 1: clear `color` first, 0: keep it
  int32_t clear_depth;
  double r, g, b, a;     // premultiplied
  double depth_value;
  int32_t clear_stencil; // of a depth texture that has one
  uint32_t stencil_value;
  int32_t drop_depth;    // 1: nobody needs `depth`, or its stencil, after the pass
} vgpu_pass_desc;

typedef struct vgpu_pass_target {
  vgpu_texture *color;
  vgpu_texture *resolve; // or NULL
  int32_t clear;
  int32_t keep;          // 1: what `resolve` was made from stays, for a later pass
  double r, g, b, a;
} vgpu_pass_target;

// `library`: the path of another wgpu-native, or "" for the one that is linked. Opening again after it worked does nothing.
int32_t vgpu_open(const char *library);
// Instead of `vgpu_open`: no GPU and no library. What is asked for is checked and written down, nothing is
// drawn, and every read back fails. `vgpu_calls`: what was asked since the last time, a line each.
int32_t vgpu_open_none(void);
const char *vgpu_calls(void);
// The device can go away: the GPU was taken out, reset, or doesn't answer (30 s). Then what makes something
// gives NULL, what draws does nothing, `vgpu_submit` gives 1, and `vgpu_error` says why. What the old one
// made is only good for freeing; a surface goes on.
// vgpu_reopen: a new device when the last one is lost, else nothing. 0: it is there
// (vgpu_generation went up), or it is still coming, as in a browser: then vgpu_lost stays 1,
// and it is asked for again at the next frame. 1: there is none, vgpu_error says why.
int32_t vgpu_lost(void);
int32_t vgpu_generation(void);       // counts the devices
int32_t vgpu_reopen(void);           // when it is lost, else nothing
void vgpu_lose(void);                // gives the device up, as if it were lost (tests)
void vgpu_gives_up(void);            // no other device is asked for any more: where a page shows the program, it says so if that ends now
const char *vgpu_error(void);        // the last failure, "" when none; valid until the next call
int64_t vgpu_error_count(void);      // validation errors so far: 0 in a correct program
const char *vgpu_adapter_name(void);
int32_t vgpu_adapter_kind(void);     // what kind of card it is: 0 unknown, 1 integrated (shares the memory), 2 discrete, 3 software
int32_t vgpu_most_buffers(void);     // storage buffers that one shader may have: 8 to 16
int32_t vgpu_most_textures(void);    // textures that one shader may have in slots: 16 to 64
int32_t vgpu_most_in_array(void);    // textures that the arrays of one shader may have together: 0 without arrays, else up to 1024
int64_t vgpu_memory(void);           // bytes of GPU memory this process holds now, 0 when not known

// What the next buffer, texture, pass or pipeline that is made is called: in Metal's captures and in errors.
void vgpu_name(const char *name);

// How long passes take. `vgpu_time(1)` begins to measure those that follow, `vgpu_time(0)` ends it; it gives
// 1 when the GPU has no clock. `vgpu_timed`: 1, and when the next pass that is done began and ended, in ms
// by the GPU's clock, in the order they were submitted; or 0.
int32_t vgpu_time(int32_t on);
int32_t vgpu_timed(double *into);
const char *vgpu_timed_name(void); // of the pass `vgpu_timed` gave last
int64_t vgpu_timed_submit(void);   // and which submit it was in, as `vgpu_submits` counts them
int64_t vgpu_submits(void);        // submits so far
int64_t vgpu_unsent(void);        // about how many bytes were made or written since the last one, and are kept until then
int64_t vgpu_untimed(void);        // passes so far that should have been timed and never will be told of
int64_t vgpu_answered(void);       // the last submit of which, and of all before it, nothing more will be told

vgpu_buffer *vgpu_buffer_new(uint64_t size, int32_t usage);
void vgpu_buffer_write(vgpu_buffer *b, uint64_t offset, const void *data, uint64_t size);
// The same for the bytes of `data` from `skip` on. `offset` and `size` are multiples of 4.
int32_t vgpu_buffer_write_from(vgpu_buffer *b, uint64_t offset, const void *data, uint64_t skip, uint64_t size);
void vgpu_buffer_free(vgpu_buffer *b); // work already recorded or submitted still has it

typedef struct vgpu_texture_desc {
  int32_t width, height, format, usage;
  int32_t samples;       // 1 or 4
  int32_t mips;          // levels, the full size included
  int32_t layers;        // 6 (or 6 n) for a cube
  int32_t shape;         // VGPU_SHAPE_*
} vgpu_texture_desc;
vgpu_texture *vgpu_texture_new(const vgpu_texture_desc *d);
// Some levels and layers of `t` as a texture of its own, of the size of level `mip`. It keeps `t`'s memory.
// A view of a surface's frame is good for as long as the frame is, and freed at any time.
vgpu_texture *vgpu_texture_view(vgpu_texture *t, int32_t shape, int32_t mip, int32_t mips, int32_t layer,
                                int32_t layers);
// Writes to the first level and layer.
int32_t vgpu_texture_write(vgpu_texture *t, int32_t x, int32_t y, int32_t w, int32_t h, const void *data,
                           int32_t bytes_per_row);
// The same for `count` floats, stored as halves.
int32_t vgpu_texture_write_halves(vgpu_texture *t, int32_t x, int32_t y, int32_t w, int32_t h, const float *data,
                                  uint64_t count);
// Copies all of `from`'s first level and layer into the upper left of `to`: in order with the writes, before what is recorded
// and not submitted. What was drawn into `from` and isn't submitted is not in it. 0, or 1 with `vgpu_error`.
int32_t vgpu_texture_write_texture(vgpu_texture *to, vgpu_texture *from);
void vgpu_texture_free(vgpu_texture *t);

// Reading back. Starting submits what was recorded and copies the bytes of that moment; the call that
// finds the copy done (`vgpu_read_done`: 0 not yet, 1 done, -1 failed) never waits, `vgpu_read_wait` does.
vgpu_read *vgpu_buffer_read_start(vgpu_buffer *b, uint64_t offset, uint64_t size);
vgpu_read *vgpu_texture_read_start(vgpu_texture *t); // the first level and layer, rows without padding
int32_t vgpu_read_done(vgpu_read *r);
int32_t vgpu_read_wait(vgpu_read *r);
int32_t vgpu_read_take(vgpu_read *r, void *into, uint64_t size); // once, when done
int32_t vgpu_read_take_halves(vgpu_read *r, float *into, uint64_t count);
void vgpu_read_free(vgpu_read *r);                               // at any time

typedef struct vgpu_sampler_desc {
  int32_t linear, repeat, mirror;
  int32_t smooth_mips;   // 1: between two levels, 0: the nearest
  int32_t compare;       // 0: a plain sampler; else 1 + VGPU_COMPARE_*, a sampler_comparison
  int32_t anisotropy;    // 1 to 16; more than 1 needs `linear` and `smooth_mips`
} vgpu_sampler_desc;
vgpu_sampler *vgpu_sampler_new(const vgpu_sampler_desc *d);
void vgpu_sampler_free(vgpu_sampler *s);

vgpu_shader *vgpu_shader_new(const char *wgsl, uint64_t length);
void vgpu_shader_free(vgpu_shader *s);
vgpu_pipeline *vgpu_pipeline_new(vgpu_shader *s, const char *vertex, const char *fragment,
                                 const vgpu_pipeline_desc *desc);
vgpu_pipeline *vgpu_compute_new(vgpu_shader *s, const char *entry);
void vgpu_pipeline_free(vgpu_pipeline *p);

// A pipeline to be made, on whatever thread runs the job: it has copies of all it is given. `count` targets
// take the place of the description's one colour (0: they don't).
vgpu_job *vgpu_job_render(const char *wgsl, uint64_t length, const char *vertex, const char *fragment,
                          const vgpu_pipeline_desc *desc, const vgpu_target *targets, int32_t count);
vgpu_job *vgpu_job_compute(const char *wgsl, uint64_t length, const char *entry);
int32_t vgpu_job_run(vgpu_job *j);          // 0: made; 1: the shader is wrong; 2: the pipeline is;
                                            // 3: the device was lost. Then `take` gives NULL, as it may after 0
const char *vgpu_job_error(vgpu_job *j);
vgpu_pipeline *vgpu_job_take(vgpu_job *j);  // what was made or NULL; the job is gone

vgpu_bindings *vgpu_bindings_new(vgpu_pipeline *p, int32_t group, const vgpu_binding *entries, int32_t count);
void vgpu_bindings_free(vgpu_bindings *b);

// A window's surface: `handle` is what the platform package's `vui_window_surface` gives, the CAMetalLayer on macOS.
// An odd handle is a ghost's, a window that only tests have: the address of an int32_t, plus 1, that isn't 0 while the
// ghost is shown and is never given back, so the surface may outlive the ghost. It is drawn into a texture.
// `latency`: frames in flight, 1 to 3. `clear`: what is behind the window shows where a frame isn't opaque (its colours are
// premultiplied); an error where this window can't. A ghost takes both. (On X11 a window that has an
// alpha shows it without `clear` too.)
vgpu_surface *vgpu_surface_new(void *handle);
// The format to give `vgpu_surface_configure`, and to make pipelines with that draw into a window: BGRA8 on the desktops and on
// iOS, RGBA8 on Android, which has no other of the two. Also before `vgpu_open`.
int32_t vgpu_window_format(void);
int32_t vgpu_surface_configure(vgpu_surface *s, int32_t width, int32_t height, int32_t format, int32_t vsync,
                               int32_t latency, int32_t clear);
// The frame's texture, never by `vgpu_texture_free` but by `vgpu_surface_present`; NULL: skip this frame (configure again).
// Again before it was presented: the same one.
vgpu_texture *vgpu_surface_acquire(vgpu_surface *s);
void vgpu_surface_present(vgpu_surface *s);
// How many of its frames are over. Another number than when a frame was acquired: that one is none any more, also where nobody here gave
// it back, as a phone takes the surface away in the middle of a picture.
int32_t vgpu_surface_over(const vgpu_surface *s);
void vgpu_surface_free(vgpu_surface *s);

// Recording: one encoder at a time, begun by the first pass or copy after a submit.
void vgpu_pass_begin(const vgpu_pass_desc *desc);
// The same with `count` colour targets in the place of the description's one.
void vgpu_pass_begin_targets(const vgpu_pass_desc *desc, const vgpu_pass_target *targets, int32_t count);
void vgpu_pass_pipeline(vgpu_pipeline *p);
void vgpu_pass_bind(int32_t group, vgpu_bindings *b);
void vgpu_pass_scissor(int32_t x, int32_t y, int32_t w, int32_t h);
void vgpu_pass_viewport(double x, double y, double w, double h, double near, double far);
void vgpu_pass_stencil(uint32_t reference);
void vgpu_pass_index(vgpu_buffer *b, int32_t wide); // wide: 32-bit indices, else 16
void vgpu_pass_draw(int32_t vertices, int32_t instances, int32_t first_vertex, int32_t first_instance);
void vgpu_pass_draw_indexed(int32_t indices, int32_t instances, int32_t first_index, int32_t base_vertex,
                            int32_t first_instance);
// The same with its five numbers, 32 bits each and in that order, read from `b` (made with VGPU_BUFFER_INDIRECT) at byte
// `offset`, a multiple of 4, when the GPU gets there: so a shader may have written them.
// - `base_vertex` and `first_instance` are 0: what a shader sees of another value isn't the same on every system.
// - No pass that draws both writes a buffer and draws by it: the dispatch that fills it is in a compute pass before. (Each
//   dispatch is by itself: an earlier one of the same pass may write what a later one goes by.)
// - Nobody checks what the GPU wrote (wgpu's own check is off, as it costs a pass). Whoever writes the numbers keeps them
//   within the index buffer.
void vgpu_pass_draw_indexed_indirect(vgpu_buffer *b, int64_t offset);
void vgpu_pass_end(void);
void vgpu_compute_begin(void);
void vgpu_compute_pipeline(vgpu_pipeline *p);
void vgpu_compute_bind(int32_t group, vgpu_bindings *b);
void vgpu_compute_dispatch(int32_t x, int32_t y, int32_t z);
// The same with x, y and z read from `b`, as above, at most 65535 each.
void vgpu_compute_dispatch_indirect(vgpu_buffer *b, int64_t offset);
void vgpu_compute_end(void);
// 0, or 1: what was recorded is not valid, and was dropped; 2: a pass is open, nothing was done.
int32_t vgpu_submit(void);
// Submits, and waits until the GPU has done everything. As `vgpu_submit`: 1 also when the device was lost.
int32_t vgpu_wait(void);
// The same without waiting: submits, and `vgpu_idle_done` says whether the GPU has done all that it was given by then: 0 not yet,
// 1 done, -1 the device was lost. NULL: a pass is open, the device is lost, or what was recorded was not valid and was dropped.
typedef struct vgpu_idle vgpu_idle;
vgpu_idle *vgpu_idle_new(void);
int32_t vgpu_idle_done(vgpu_idle *i);
void vgpu_idle_free(vgpu_idle *i);
int32_t vgpu_recording(void); // a number of what is recorded and not submitted yet; 0: nothing is

// Test support: a layer of no window, and whether a layer stops waiting for a drawable at some time (-1: not known).
void *vgpu_test_layer(void);
int32_t vgpu_test_gives_up(void *layer);
int32_t vgpu_test_opaque(void *layer); // whether it hides what is behind it (-1: not known)
int32_t vgpu_test_remove(void); // the system takes the device away; 0: that can't be asked of it here
// Test support: called before opening (or `vgpu_reopen`), the next device gives no more than WebGPU promises on every card.
void vgpu_test_least(int32_t on);
// Test support: `vgpu_window_format` gives this one from now on, as on another system; 0: the system's own again.
void vgpu_test_window_format(int32_t format);
// Test support: a ghost's handle, or with one that number of it; and what was drawn into its surface last (NULL: nothing).
void *vgpu_test_ghost(void *handle, int32_t shown);
vgpu_read *vgpu_test_ghost_read(vgpu_surface *s);
// Test support: what a phone does to every surface there is as it takes them away.
void vgpu_test_going(void);

#endif
