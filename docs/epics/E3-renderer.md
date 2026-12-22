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
