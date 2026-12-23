The headers that `native/linux` is compiled with, as Velt finds no other library's by itself. Unchanged but for an address in a comment, from FreeType
2.13.2, HarfBuzz 8.3.0 and fontconfig 2.15.0; FreeType's licence is `COPYING-FreeType`, the others' (MIT's kind) is in each file. The libraries are opened
at run time (`../libs.c`). ICU's and libhyphen's few functions are declared in `../marks.c`.
