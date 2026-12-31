// sound, for the browser's mixer: what our C and dr_libs need of <math.h> (web.c has what isn't an instruction).
#ifndef VSND_WEB_MATH_H
#define VSND_WEB_MATH_H
#define isfinite(x) __builtin_isfinite(x)
#define fabsf __builtin_fabsf
#define fabs __builtin_fabs
#define sqrtf __builtin_sqrtf
#define sqrt __builtin_sqrt
#define ceilf __builtin_ceilf
#define ceil __builtin_ceil
#define floor __builtin_floor
// (Not the instructions: they are slower, as they look at each number for being none.)
static inline float fmaxf(float a, float b) { return a > b ? a : b; }
static inline float fminf(float a, float b) { return a < b ? a : b; }
double sin(double x);
float sinf(float x);
float cosf(float x);
#endif
