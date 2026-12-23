// The three functions wgpu.c opens its library with, until os.h has them (epic E13).
#ifndef VGPU_WIN_DLFCN_H
#define VGPU_WIN_DLFCN_H

enum { RTLD_NOW = 2, RTLD_LOCAL = 0 };
void *dlopen(const char *path, int flags);
void *dlsym(void *library, const char *name);
char *dlerror(void);

#endif
