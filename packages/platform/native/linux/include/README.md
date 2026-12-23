The headers that `native/linux` is compiled with, as Velt finds no other library's by itself. Unchanged, from Wayland
1.22, libxkbcommon 1.6 (their licence, MIT, is in each file) and X.Org (`X11/COPYING-*`). The libraries are opened at run
time (`../libs.h`, `../x11.c`). `../protocols` is written by wayland-scanner 1.22 from Wayland's own protocol and
wayland-protocols 1.45.
