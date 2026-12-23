# Contracts

What the epics build against. The types are the code itself: each package's `src/lib.velt` is its
contract, and works today in a thin version, so nobody needs a fake. An epic replaces the inside of
its package and may **add** to its contract. Renaming, removing or changing the meaning of something
goes through the integrator, who changes every user of it in the same commit.

| Contract | Where | Promises | Owner |
|---|---|---|---|
| Platform | `packages/platform/src/lib.velt` | One thread. Events come in order from `win.next()`. `frame` comes only after `requestFrame()`, once. A `resize` runs a turn inside the OS's own resize, so a frame can be drawn before the new size shows. An event is delivered at once even when the program itself caused it. | E1 |
| GPU | `packages/gpu/src/lib.velt` | WGSL. Vertex data comes from storage buffers. `Surface.acquire()` is null when hidden: skip the frame. Colours in targets are premultiplied. A pass with `dropDepth` doesn't store its depth: it needs a depth texture that nobody reads. | E2 |
| Scene | `packages/scene/src/lib.velt` | Lengths in points, painting order is call order, clips nest, `layer(texture, …)` puts a texture of ours between items. Colours given are not premultiplied. | E3 |
| Text | `packages/text/src/lib.velt` | `shape()` gives glyphs by (`font`, `glyph`), places in points from the top left, `cluster` as UTF-16 index. `rasterize()` gives coverage or premultiplied RGBA. No OS type leaks. | E4 |
| Layout | `packages/layout/src/lib.velt` | `Tree` of indices, `LayoutStyle` in, `x y width height` out (relative to the parent). `contents` nodes have no box. `measure(id, width)` asks for a text's size. Nothing shrinks along an axis that its parent scrolls: rows keep their heights and go beyond its end. | E5 |
| Reactive | `packages/reactive/src/lib.velt` | Effects run at `flush()`, once each however many of their sources changed; their order is not promised. A scope's end ends everything made in it. | E6 |
| Elements | `packages/core/src/element.velt` | One table, ids from the layout tree. Freed ids are used again: never keep one past its element. | E7 |
| JSX | `packages/core/src/jsx-runtime.velt` | SignalX's model (`docs/epics/E6-components.md`): setup runs once and returns the render function, which runs again when a signal it read changes. An `Element` is a node, a text, a number, a boolean, null or undefined; `Children` is one or lists of them, `Child` what may stand in a list. An app is `() => <App />`. | E6 |
| Style, theme | `packages/core/src/{style,theme}.velt` | CSS's names and meanings. Components use theme roles, never colours. | E7 |
| Testkit | `packages/testkit/src/lib.velt` | `picture()` draws off the screen, `golden()` compares. | integrator |

## Not made yet, agreed here

- **Custom layers** (E8, E16): an element `canvas` with `onDraw(target: Texture, time: f64)`; core makes
  the texture at the element's size in pixels and paints it with `Scene.layer`.
- **Style fields for E3 and E5** (gradients, blur, grid): the epic proposes the field, the integrator adds it.
- **Roles** (E10): `role` and `label` are in the element table now; components must set them.
