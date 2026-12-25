// As much of WGSL as a pipeline's description must agree with (none/): its functions, its resources, and
// which functions use which. Types, expressions and names inside functions are not looked at.
#ifndef VGPU_WGSL_H
#define VGPU_WGSL_H

#include <stddef.h>
#include <stdint.h>

enum { WGSL_VERTEX = 1, WGSL_FRAGMENT = 2, WGSL_COMPUTE = 4 };
enum { WGSL_STORAGE, WGSL_UNIFORM, WGSL_SAMPLER, WGSL_COMPARISON, WGSL_TEXTURE, WGSL_STORAGE_TEXTURE };
enum { WGSL_FLAT, WGSL_ARRAY, WGSL_CUBE, WGSL_CUBE_ARRAY, WGSL_OTHER_SHAPE };
enum { WGSL_MOST = 128 }; // resources, and functions

typedef struct { const char *at; int32_t length, line, column; } wgsl_token;
typedef struct {
  int32_t group, binding;             // -1: given by a constant, which isn't worked out
  int32_t kind, shape, depth, many;   // `depth`: a texture_depth_*, `many`: a multisampled one
  int32_t list;                       // 0, or how many a binding_array of it has; -1: that isn't a number
  int32_t writes;                     // a buffer that is read_write
  int32_t named;                      // its type is a name of the shader's own (`alias`), which isn't followed: `kind` means nothing
  char numbers;                       // what is in a texture: 'f', 'u' or 'i'
  char name[64];                      // cut short
} wgsl_resource;
typedef struct { wgsl_token name; int32_t stage, from, to; } wgsl_function; // its tokens

typedef struct {
  char *text;
  wgsl_token *tokens;
  int32_t count, resources, functions;
  wgsl_resource resource[WGSL_MOST];
  wgsl_function function[WGSL_MOST];
  char error[512]; // "" when there is none; as naga says it, with its place
} wgsl;

// Whether something in `text` is nested so deep (brackets, a long sum, `else if` after `else if`) that what
// goes down into it by calling itself runs out of stack. Gives the place where it gets too deep.
int32_t wgsl_deep(const char *text, size_t length, int32_t *line, int32_t *column);
wgsl *wgsl_read(const char *text, size_t length);
void wgsl_free(wgsl *w);
// Marks what the entry point uses, itself or through what it calls. 0: there is no such entry point.
int32_t wgsl_uses(const wgsl *w, const char *entry, size_t length, int32_t stage, uint8_t used[WGSL_MOST]);

#endif
