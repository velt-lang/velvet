The headers of PipeWire 1.0.5 (https://pipewire.org) that `../pipewire.c` is compiled with, unchanged and only those it
needs, as Velt finds no other library's by itself. Their licence, MIT, is in
`COPYING-pipewire`, and who wrote each stands at its head (Wim Taymans; for one, Red Hat). The library is opened at
run time. ALSA has none here: `../alsa.c` declares the few functions it calls.
