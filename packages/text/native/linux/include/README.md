The headers that `native/linux` is compiled with, as Velt finds no other library's by itself. Unchanged, from FreeType
2.13.2, HarfBuzz 8.3.0 and fontconfig 2.15.0; each file has its licence (FreeType's own, or MIT). The libraries are opened
at run time (`../libs.c`). ICU's and libhyphen's few functions are declared in `../marks.c`.
