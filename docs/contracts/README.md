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
| Elements | `packages/native/src/element.velt` | One table, ids from the layout tree. Freed ids are used again: never keep one past its element. | E7 |
| JSX | `packages/native/src/jsx-runtime.velt` | SignalX's model (`docs/epics/E6-components.md`): setup runs once and returns the render function, which runs again when a signal it read changes. An `Element` is a node, a text, a number, a boolean, null or undefined; `Children` is one or lists of them, `Child` what may stand in a list. An app is `() => <App />`. | E6 |
| Style, theme | `packages/native/src/{style,theme}.velt` | CSS's names and meanings. Components use theme roles, never colours; `checkTheme` finds those that can't be read on another. | E7 |
| Testkit | `packages/testkit/src/lib.velt` | `picture()` draws off the screen, `golden()` compares. | integrator |

## Elements of other packages

A 3D canvas, a video or a chart is an element of its own package, not of core. The base is
`packages/native/src/custom.velt`; `packages/canvas3d` is the example. Such a package has:

1. **A class for each kind, `extends Custom`.** Core makes one with each element and calls it: `set` for each
   attribute that is another now (false: core takes it, as for a `<view>`: `style`, `onPress`, `ref` …), `applied`
   after them, `end` when the element goes. It keeps its `place`, not the element. Free in `end` what it has on
   the GPU: a `ref` or a handler may keep the object longer. A value comes as an `any`, and a cast is exact: a
   `Signal<f64>` is no `Signal<Vec3 | f64>`, and nothing tells which it is. So only one type may come by a signal:
   `Bind<Vec3> | f64`.
2. **A tag:** `const VIDEO = new Tag("video", (place) => new Video(place))`. It is laid out, painted, hit, focused
   and scrolled as a `<view>`; children lie over it. With `{ box: false }` it has no box and is there for the
   custom element it is in (a mesh in its canvas), which its constructor finds with `customsAround(place.id)`.
3. **The types of its tags**, `src/intrinsic.velt`: `IntrinsicElements`, core's and its own, and no code.
4. **A JSX runtime**, `src/jsx-runtime.velt`, with core's `jsxWithTags` as its `jsx`. A file that uses the tags
   begins with `/** @jsxImportSource velvet/canvas3d */`, or its package says it for all (`jsx: { importSource }`).

A file has one runtime. An app's is `velvet/native` (core, as this page calls it): its tags' attributes keep their types, and it knows
nothing of other packages: their tags are an error there, "Property 'canvas3d' does not exist on type
'JSX.IntrinsicElements'", until the file begins with their package's line. In such a file core's tags are the same and
cost more, as each attribute goes through an `any` at each render: 200 elements with four attributes take memory 2,416
times instead of 1,415, and a tenth to a third longer (on a busy Mac). So let it have the canvas and what is in it, and
the page around it a file of its own.
The tags' types come from `intrinsic.velt` and not from a file that makes the tags, so that a runtime for the tags of
several packages can join them (`three.IntrinsicElements & video.IntrinsicElements`) without all their code.

What core promises:

- `paint(on)` is called with the place in points, the scale and the corners, over the background and under the
  children, and only when some of it can be seen. It paints into `on.scene`; clips, scrolling and opacity
  are there already.
- `textColor()` is the colour that a text there would have: its style's, else the nearest's around it. A change of it has the element
  painted anew, so ask in `paint` and keep nothing.
- After whatever happens it asks `changed()`. When only custom elements changed, it calls `redraw()` and paints
  nothing: one that draws into a texture it gave to `Scene.layer` brings that up to date and returns true.
- While `ticks()` is true and it can be seen, `tick(now, passed)` comes before each frame. Nothing else keeps
  frames coming: a page that stands still costs nothing.
- `hit(x, y)` says which element is there: itself, or one of its own without a box. Presses, hovers and bubbling
  then go as for every element.
- `textClient()` gives a `TextClient` (`packages/native/src/text-client.velt`) when one types into the element: while it
  has the focus that gets text, input methods, the system's edit commands and the clipboard, as an `<input>` does, after
  `onKey`, which may stop them. Its `told` says which paragraphs a screen reader hears of; `packages/code` is the
  example. It may give another one later: that one isn't told that the element has the focus already, so whoever
  changes it says so.

## Not made yet, agreed here

- **Style fields for E3 and E5** (gradients, blur, grid): the epic proposes the field, the integrator adds it.
- **Roles** (E10): `role` and `label` are in the element table now; components must set them.
