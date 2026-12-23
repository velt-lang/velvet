# E14: Linux

**Folders:** `packages/{platform,text,sound,media,gpu}/native/linux`, `parked/linux`, the Linux parts of `scripts/`. **Goal:** Velvet's apps
and games run on current desktops, Wayland first and X11 beside it. **Done when:** every package's tests pass there, and the
showcase and Lamplight run.

The same rule as for Windows (`E13-windows.md`): what differs lives behind the C headers in `packages/*/native/*.h`; a header that
thinks in Mac terms is changed for all, through the integrator.

| Task | What | Test |
|---|---|---|
| 1 Ground | The pinned Velt compiler built on Linux; the scripts; wgpu-native's Linux library, pinned by its sum. Packages without a screen first: `reactive`, `layout`, `math`, `core` with a stage and no window. | Their tests, unchanged |
| 2 A window | `platform`: Wayland (xdg-shell, fractional scale, decorations of its own where the desktop has none) and X11, chosen at run time; the loop hosted with `ForeignLoop` over their file descriptors. `parked/linux` holds an older GLFW glue to look at, not to build on. `gpu`: Vulkan surfaces. | `apps/hello`'s test on a headless compositor (weston) and on Xvfb |
| 3 Text | `text`: FreeType, HarfBuzz, fontconfig, line breaks by ICU or libunibreak, behind `text.h`. | The package's tests; golden images of its own |
| 4 Input | xkbcommon keys, pointer with scroll phases, pointer lock, touch, gamepads (evdev), input methods (text-input-v3, IBus), clipboard, cursors. | Events sent for tests |
| 5 Sound, pictures | `sound`: PipeWire, ALSA where there is none. `media`: libpng and libjpeg-turbo, or decoders of our own. | The packages' tests |
| 6 Feel | Dark mode and accent from the portal, frame pacing by presentation feedback, both desktops tried by a person. | Measured against the budget |

A machine without a graphics card can draw with Mesa's lavapipe (Vulkan on the CPU): right for goldens and tests, not for speed.

Tests see one set of fonts (`scripts/fonts-linux.conf`, which `scripts/env.sh` sets), as Linux' own pictures (`tests/golden/linux`)
are made with it. Debian and Ubuntu call the packages `fonts-dejavu-core`, `fonts-dejavu-mono`, `fonts-noto-cjk`,
`fonts-noto-color-emoji` and `fonts-tlwg-loma-otf` (Thai). Words are hyphenated with `libhyphen0` and a language's rules, for the
tests `hyphen-en-us`; without them those tests are left out, and say so.

Known, and left as it is: the first text input on X11 sets the program's locale for characters (`setlocale`, which Xlib's input methods
need), while other threads may be using it.
