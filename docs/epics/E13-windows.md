# E13: Windows

**Folders:** `packages/{platform,text,sound,media,gpu}/native/win`, the Windows parts of `scripts/`. **Goal:** Velvet's apps and
games run on Windows 11 (x64) from the same source, and feel like Windows apps. **Done when:** every package's tests pass
there, and the showcase and Lamplight run.

A Windows computer with a touch screen, its keyboard on the screen and its pen: [the plan](E13-touch.md).

The rule that makes this possible: Velt code never asks which OS it is on. What differs lives behind the C headers in
`packages/*/native/*.h`, whose macOS side in `native/mac` is the model. A header that turns out to think in Mac terms is
changed for all, through the integrator, with both sides in one change.

| Task | What | Test |
|---|---|---|
| 1 Ground | The pinned Velt compiler built on Windows; `scripts/env.sh`, `dev.sh`, `limit.pl`, `check.sh` working in Git Bash; wgpu-native's Windows library, pinned by its sum. Packages without a screen first: `reactive`, `layout`, `math`, `core` with a stage and no window. | Their tests, unchanged |
| 2 A window | `platform`: Win32 window, its loop hosted as AppKit's is (`ForeignLoop`, a wake from any thread), size and scale per monitor, close. `gpu`: a surface from an `HWND` on Direct3D 12, Vulkan as the other choice. | `apps/hello`'s test; a window in a hidden desktop or never shown |
| 3 Text | `text`: DirectWrite for shaping, breaking, fallback, metrics and glyph pictures, behind `text.h`. | The package's tests; golden images of its own for Windows |
| 4 Input | Keys by place and by meaning, mouse, precision touchpad with phases, wheel, pointer lock, pen and touch as pointers, gamepads (GameInput or XInput), input methods (TSF), clipboard, cursors. | Events sent for tests, as on macOS |
| 5 Sound, pictures | `sound`: WASAPI behind `sound.h`, a device that goes and comes. `media`: Windows Imaging Component. | The packages' tests |
| 6 Feel | Title bar and dark mode, snapping, live resizing without a flicker, frame pacing measured, `mod` is Control. | Measured against the budget in the epics |

Start with 1 and 2 and report as soon as a window shows a rectangle and a text drawn by the GPU: that is the proof that the
shared design holds, and what bends it is the most useful thing to know early.

Machines with a person at them: no windows in front without need, no system-wide input, nothing audible, no settings changed.

## For somebody at a Windows PC to try

Tests play these by Windows' messages, to windows that are never shown. No hand has tried them yet:

- a precision touchpad: two fingers apart and together zoom, and the zoom ends shortly after they are lifted;
- a touch screen: fingers in the content, one on a title bar that the app draws, one while a menu is open;
- an input method (Japanese, Chinese), with its list of words beside the caret; converting once more;
- a gamepad that comes and goes; sound, and another device chosen while it plays;
- a window dragged between displays of different scale, maximised, snapped, and from Windows 11's menu on the maximise button;
- light and dark, and another accent, chosen in Windows' settings while the app runs.
