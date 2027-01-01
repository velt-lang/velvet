# E3: 2D renderer

**Folder:** `packages/scene`. **Goal:** everything CSS paints, and more. **Done when:** golden images match
and 10,000 rectangles stay within budget (1 ms CPU to fill and submit, release).

| Task | What | Test |
|---|---|---|
| 1 (a) Rectangles | A radius per corner, a border per side, dashes, linear, radial and conic gradients with stops. | Goldens |
| 2 (a) Shadows | Inner shadows, spread, several per element. | Goldens |
| 3 (b) Images | `Scene.image` with fit, rounding, tint; an atlas for small ones, own textures for large. | Goldens |
| 4 (b) Atlas | Full atlas: the least used glyphs leave, not all of them. More pages. No glyph missing in any frame. | 50,000 different glyphs over many frames |
| 5 (c) Paths | Fill and stroke with joins and caps, antialiased. | Goldens beside a CoreGraphics picture |
| 6 (d) Layers | Group opacity, rounded clips, transforms (translate, scale, rotate). | Goldens |
| 7 (d) Effects | Backdrop blur, blend modes, a custom WGSL effect over a layer. | Goldens |

**Watch out:** one draw call for ordinary UI is what makes it fast. A new kind goes in the one shader
unless it needs its own target. `INSTANCE` in `scene.velt` and `Item` in `shader.velt` change together.

Whoever makes a `Stage`, a `Scene` or this package's `Renderer` disposes it: textures and buffers are not freed by
themselves. `run` does so for its window. (A `Renderer` of velvet/3d also goes when nothing holds it any more.)

**Later:** an atlas makes its pages (4 MB for letters, 16 MB for what has colours) and sends its glyphs as soon as
something is painted, though nobody may ever draw it. If it kept the glyphs until a renderer asks for its textures, a
stage without a renderer, as most tests have, would take nothing of the graphics card. Until then `packages/gpu` sends
off what waits once it is much (`unsent` in `native/wgpu.c`).
