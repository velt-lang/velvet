# Writing a package for Velvet

A package adds components to Velvet without a change to Velvet. There are three kinds, and the only question that tells them apart is: **does it
write a tag?** A tag belongs to one target (`<span>` to a page and a server, `<view>` to a window), so a file with a tag is for that target.

| Kind | It imports | `jsx.importSource` | It stands |
|---|---|---|---|
| A. No tag of its own | `velvet/core` | `velvet/core` | in a window, a page and a server's HTML |
| B. For one target | `velvet/web`, `velvet/web/page` or `velvet/native` | that target's | there alone; elsewhere it is an error while one types |
| C. One thing, a half for each target | each half its target's | each half its own | the app names the half: `icons/web`, `icons/native` |

A package with native code of its own, in the language C, is built as the third kind: [part D](#d-something-the-system-knows-with-c-of-its-own).

Every piece of code here is a file of `scripts/outside`, which `scripts/outside-test.sh --packages` publishes to a folder, installs by version and
runs (those that ask a person something: `scripts/outside/asks.sh`); `scripts/outside/guide.pl` fails when this page and those files differ.

A package is a folder with a `package.velt`. `scripts/outside/picker/src/lib.velt` is `src/lib.velt` in the folder of the package `picker`, and after each change
of a `package.velt` comes `velt install`. Where the text shows a part of a file, the folder here has all of it:

| Part | The packages' folders |
|---|---|
| A | [`caption`](../scripts/outside/caption), [`picker`](../scripts/outside/picker) |
| B | [`root-label`](../scripts/outside/root-label) |
| C | [`icons`](../scripts/outside/icons), [`icons-web`](../scripts/outside/icons-web), [`icons-native`](../scripts/outside/icons-native); the outlines: [`outlines`](../scripts/outside/outlines), [`outlines-web`](../scripts/outside/outlines-web), [`outlines-native`](../scripts/outside/outlines-native); the font: [`glyphs`](../scripts/outside/glyphs), [`glyphs-web`](../scripts/outside/glyphs-web), [`glyphs-native`](../scripts/outside/glyphs-native), [`glyphs-font`](../scripts/outside/glyphs-font) |
| D | [`machine`](../scripts/outside/machine), [`machine-web`](../scripts/outside/machine-web), [`machine-native`](../scripts/outside/machine-native); who is asked first: [`microphones`](../scripts/outside/microphones), [`hears`](../scripts/outside/hears) |
| The app that uses them | [`app`](../scripts/outside/app) |

## A. No tag: for every target

The package names `velvet/core` and nothing else, and says that its JSX is the core's.

**`scripts/outside/caption/package.velt`**
```ts
import type { Package } from "velt/package";

export const pkg: Package = {
  name: "caption",
  version: "1.0.0",
  jsx: { importSource: "velvet/core" },
  dependencies: {
    "velvet/core": "^0.1.0",
  },
};
```

What it shows comes from whoever uses it: a function in a prop (or a slot, `Define.Slot`), which gives that target's own tags.

**`scripts/outside/caption/src/lib.velt`**
```tsx
import { component, type Child } from "velvet/core";

type Props = { title: string; mark: () => Child };

export const Caption = component<Props>(({ props }) => () => (
  <>{props.mark()} {props.title}</>
));
```

A tag in such a file is refused when it is checked: the core has none.

### Slots, a model, and another package underneath

A package without tags may stand on another one without tags, and hand on what it is given. This one puts a line above the list of
`velvet/headless`; it names both packages it imports from:

**`scripts/outside/picker/package.velt`**
```ts
import type { Package } from "velt/package";

export const pkg: Package = {
  name: "picker",
  version: "1.0.0",
  jsx: { importSource: "velvet/core" },
  dependencies: {
    "velvet/core": "^0.1.0",
    "velvet/headless": "^0.1.0",
  },
};
```

What a component takes beside its props is declared with them: `Define.Slot<"row", ChoiceRow>` is a slot `row` that is given a value,
`Define.Slot<"default">` what stands between the tags, and `Define.Model<string | null>` a value that the component shows and changes: in the
setup `props.model.value`, on the tag `model={chosen}` (a signal) or `model={() => form.trip}`. Null is a choice of nothing; write it to clear one.

**`scripts/outside/picker/src/lib.velt`**
```tsx
import { component, Define, type Child } from "velvet/core";
import { Choice } from "velvet/headless";
import type { ChoiceFrame, ChoiceRow } from "velvet/headless";

// A list with a line above it that says what is chosen. It has no tag: the app gives the rows and the element around them, and what stands
// between its tags comes last. The model is the chosen name, or null for nothing. `clear`: the app's own control for choosing nothing; it is
// given what a press on it is to do.
type Props = { title: string; names: string[]; clear: (press: () => void) => Child } & Define.Model<string | null> &
  Define.Slot<"row", ChoiceRow> & Define.Slot<"frame", ChoiceFrame> & Define.Slot<"default">;

export const Picker = component<Props>(({ props, slots }) => () => (
  <>
    {props.title}: {props.model.value ?? "nothing"}
    <Choice
      ids={props.names}
      model={props.model}
      slots={{
        // A slot is handed on by a function written here, which calls it: the slot itself, `frame: slots.frame`, compiles in one program and
        // not in another.
        frame: (f) => slots.frame?.(f) ?? f.rows,
        row: (r) => slots.row?.(r) ?? r.id,
      }}
    />
    {props.clear(() => {
      props.model.value = null;
    })}
    {slots.default?.()}
  </>
));
```

- A slot that isn't given is `undefined`: call it with `?.` and say what stands there instead.
- **A function in a prop may be given values and functions**, as `clear` is given what a press is to do: it is called, in every program.
  What needs care is only a function that is read out of one object and put into another, as a slot handed on is (next line).
- **Hand a slot on by a function written in place**, as above. `slots={{ row: slots.row }}` compiled for a server and was refused for a
  window: the same file, two programs.
- **So try a package without tags on every target before you publish it**, a server's program and a window's at least: it is one source, and
  each program compiles it anew. `scripts/outside/app/src/pick.velt` and `pick-window.velt` are the two for this one.

The app gives the tags, each target its own:

**`scripts/outside/app/src/pick.velt`**
```tsx
const Trips = component<{ chosen: Signal<string | null> }>(({ props }) => () => (
  <Picker
    title="Trip"
    names={["kite", "boat"]}
    model={props.chosen}
    clear={(press) => <button onClick={press}>Clear</button>}
    slots={{
      frame: (f) => <ul role="listbox" aria-label="Trips">{f.rows}</ul>,
      row: (r) => <li role="option" aria-selected={r.chosen}>{r.id}</li>,
    }}
  >
    <p>by air or by water</p>
  </Picker>
));
```

## B. For one target

The package names its target, and its files import `component` from there. Here the target is a page alone, since only a page has `root`:

**`scripts/outside/root-label/package.velt`**
```ts
import type { Package } from "velt/package";

export const pkg: Package = {
  name: "root-label",
  version: "1.0.0",
  jsx: { importSource: "velvet/web" },
  dependencies: {
    "velvet/web": "^0.1.0",
  },
};
```

**`scripts/outside/root-label/src/lib.velt`**
```tsx
import { component } from "velvet/web/page";

export const RootLabel = component<{}>(({ root }) => () => <span>{root.tagName}</span>);
```

| The file is for | `component` from | What its setup has beside the core's |
|---|---|---|
| a page and a server, which is the usual one for HTML | `velvet/web` | HTML's tags |
| a page alone | `velvet/web/page` | and `root` |
| a server alone | `velvet/web/ssr` | and `request`, `response` |
| a window | `velvet/native` | the window's tags, `window` |

A component for a page alone in a file for both, or a window's on a server, doesn't compile. Say in your README what stands in its place
elsewhere: with a package of kind A around it the app gives each target its own (`mark={() => <RootLabel />}` on a page, `mark={() => "Document"}`
on a server).

## C. One thing, a half for each target

Three packages: what the halves share, and one for each target. The app installs the shared one and the half it needs; a web app never
fetches the window's libraries.

**`scripts/outside/icons/package.velt`**
```ts
import type { Package } from "velt/package";

export const pkg: Package = {
  name: "icons",
  version: "1.0.0",
};
```

The shared package has the props and the data, and no JSX. Each shape is a module of its own, so that an app has only the shapes it names.

**`scripts/outside/icons/src/lib.velt`**
```ts
// The occupied squares in a five by five grid, counted across from the top left.
export type Shape = { cells: number[] };
export type IconProps = { shape: Shape; size: number };
```

**`scripts/outside/icons/src/kite.velt`**
```ts
import type { Shape } from "./lib";

export const kite: Shape = {
  cells: [
    2,
    6, 7, 8,
    10, 11, 12, 13, 14,
    16, 17, 18,
    22,
  ],
};
```

The page's and server's half is a package of kind B for `velvet/web`:

**`scripts/outside/icons-web/package.velt`**
```ts
import type { Package } from "velt/package";

export const pkg: Package = {
  name: "icons/web",
  version: "1.0.0",
  jsx: { importSource: "velvet/web" },
  dependencies: {
    "icons": "^1.0.0",
    "velvet/web": "^0.1.0",
  },
};
```

**`scripts/outside/icons-web/src/lib.velt`**
```tsx
import { component } from "velvet/web";
import type { IconProps } from "icons";

function square(cell: number): string {
  const x = (cell % 5) * 20;
  const y = Math.floor(cell / 5) * 20;
  return `position:absolute;left:${x}%;top:${y}%;width:20%;height:20%;background:currentColor`;
}

export const Icon = component<IconProps>(({ props }) => () => (
  <span aria-hidden="true" style={`display:inline-block;position:relative;width:${props.size}px;height:${props.size}px`}>
    {props.shape.cells.map((cell) => <span class="ink" style={square(cell)} />)}
  </span>
));
```

The window's half paints an element of its own. It allows the window's native libraries, which is why it is a package apart:

**`scripts/outside/icons-native/package.velt`**
```ts
import type { Package } from "velt/package";

export const pkg: Package = {
  name: "icons/native",
  version: "1.0.0",
  jsx: { importSource: "velvet/native" },
  allowNative: ["velvet/gpu", "velvet/platform", "velvet/text"],
  dependencies: {
    "icons": "^1.0.0",
    "velvet/native": "^0.1.0",
  },
};
```

An element of one's own is a class that extends `CustomElement` of its props' type. It has `this.props`, typed, and is told by `given` when
one of them is another value than before (as `Object.is` compares: a function or an object written in the render is a new one each time, so keep
those where they last). What it paints goes into its box.

The file begins with what it takes of Velvet, and a function that makes a small picture of the shape:

**`scripts/outside/icons-native/src/lib.velt`**
```ts
import { component, Image, Painting } from "velvet/native";
import { CustomElement, element } from "velvet/native/custom-element";
import type { Seat, Tagged } from "velvet/native/custom-element";
import type { IconProps, Shape } from "icons";

// The first proof only needs one size. Tint the alpha in the scene, so a change of colour needs no new image.
function coverage(shape: Shape): Image {
  const pixels: u8[] = [];
  for (let y: i64 = 0; y < 5; y++) {
    for (let x: i64 = 0; x < 5; x++) {
      const alpha: u8 = shape.cells.includes((5 * y + x) as f64) ? 255 : 0;
      pixels.push(255, 255, 255, alpha);
    }
  }
  return new Image(5, 5, pixels);
}
```

```ts
type MarkProps = { shape: Shape };

class MarkElement extends CustomElement<MarkProps> {
  #image: Image | null = null;

  constructor(seat: Seat<MarkProps>) {
    super(seat);
  }

  override given(before: Tagged<MarkProps> | null): void {
    if (this.props.shape !== before?.shape) {
      this.#image?.dispose();
      this.#image = coverage(this.props.shape);
    }
  }

  override paint(on: Painting): void {
    const image = this.#image;
    if (image === null) return;
    const tint = this.textColor();
    on.scene.image(image, on.x, on.y, on.width, on.height, { tint });
  }

  override end(): void {
    this.#image?.dispose();
  }
}
```

`element` makes its tag, with a name that has the package's in it. The tag takes the element's own props and all that a `<view>` takes: a
style, handlers, a label, children. A prop that is misspelt, or missing, doesn't compile; nor does a props' type with a name that a `<view>`
has too, since that prop would be the view's. (`silent` is a view's: assistive technology isn't told of the mark; the caption beside it says
what it is.)

```tsx
export const Mark = element<MarkProps>("icons-mark", (seat) => new MarkElement(seat));

export const Icon = component<IconProps>(({ props }) => () => (
  <Mark shape={props.shape} silent style={{ width: props.size, height: props.size }} />
));
```

`CustomElement` and `element` come from a module of their own, `velvet/native/custom-element`, so that an app without such an element has nothing of it.

### A set of icons by their outlines

The kite above is five by five squares, to keep the three kinds short. A real set of icons comes as SVG path data, and it is kind C once
more, three packages: `outlines` without a target, `outlines/web` and `outlines/native`. The shared one has the type, the marks, and what
reads path data, which is numbers alone.

**`scripts/outside/outlines/src/lib.velt`**
```ts
export type Outline = { box: number; d: string };
export type IconProps = { outline: Outline; size: number };
```

**`scripts/outside/outlines/src/set.velt`**
```ts
export const ring: Outline = {
  box: 24,
  d: "M12 2A10 10 0 1 1 12 22A10 10 0 1 1 12 2Zm0 5a5 5 0 1 0 0 10a5 5 0 1 0 0-10z",
};
```

A page draws path data itself: its half is one picture, in the colour of the text around it.

**`scripts/outside/outlines-web/src/lib.velt`**
```tsx
import { component } from "velvet/web";
import type { IconProps } from "outlines";

// A page draws path data itself, at any size, in the colour of the text around it.
export const Icon = component<IconProps>(
  ({ props }) => () => (
    <svg
      viewBox={`0 0 ${props.outline.box} ${props.outline.box}`}
      width={props.size}
      height={props.size}
      fill="currentColor"
      aria-hidden="true"
    >
      <path d={props.outline.d} />
    </svg>
  ),
);
```

A window's scene has boxes, texts and pictures, and no filled path. So the window's half makes a picture: the shared package reads the
path into closed lines (`M L H V C S Q T A Z`, in both cases) and says how much of each pixel they cover. Path data is a stranger's
text, so the reader refuses what is broken with the place, takes no number beyond a million and none with an exponent, and cuts a
curve into 256 pieces at most: no text makes it take memory without an end.

**`scripts/outside/outlines/src/path.velt`**
```ts
export function lines(d: string, tolerance: number): number[][] {
```

**`scripts/outside/outlines/src/cover.velt`**
```ts
export function cover(shape: readonly number[][], box: number, px: i64): number[] {
```

The picture is white, with the outline's share in its alpha, and the scene tints it: a change of colour needs no new picture. It has as
many pixels as the mark has on this screen (`on.scale` is pixels a point), so it is sharp at every scale, up to 256 pixels a side: a
logo of more than 128 points at two pixels a point is drawn from a smaller picture, and softer. And it belongs to the package,
not to one element: a hundred rows with the same mark hold one, and the last to go frees it.

**`scripts/outside/outlines-native/src/lib.velt`**
```ts
  override paint(on: Painting): void {
    // As many pixels as it has on this screen: sharp at every scale up to LARGEST, and a new picture only when that number changes.
    // (A mark larger than LARGEST pixels is a picture of that many, drawn larger: an icon is small, and a picture's memory goes by its square.)
    const px = Math.min(LARGEST, Math.max(1.0, Math.round(on.width * on.scale))) as i64;
    const key = `${px} ${this.props.outline.box} ${this.props.outline.d}`;
    if (key !== this.#key) {
      const image = take(key, this.props.outline, px);
      this.#leave();
      [this.#key, this.#image] = [key, image];
    }
    const image = this.#image;
    if (image !== null) {
      const tint = this.textColor();
      on.scene.image(image, on.x, on.y, on.width, on.height, { tint });
    }
  }
```

```ts
function take(key: string, outline: Outline, px: i64): Image {
  let have = held.get(key);
  if (have === undefined) {
    have = { image: draw(outline, px), users: 0 };
    held.set(key, have);
  }
  have.users += 1;
  return have.image;
}
```

What it took of Velvet is public, all of it: `Image`, `Painting` with its `scale`, `Scene.image` with a `tint`, `textColor()`, and the
typed element above.

Keep a picture to 256 pixels a side where you can. Of one that small Velvet has a copy beside the graphics card's, and puts it there again when the card
was lost (a laptop woke up, a driver was replaced). A larger one is only there, in an app as in a package: give it `again`, a function that is
asked for the pixels once more, `new Image(width, height, pixels, { again })`. It gives them, or `null` when that takes time; then show a new `Image`
when they are there. It is asked once for each loss: whoever may drop that work looks at `lost` when the picture is shown again. Write the function before the picture, and not into its options, when both use the same pixels.

**How others do it.** A page's browser fills a path by the rule the file names, non-zero unless it says otherwise
([`d`](https://developer.mozilla.org/en-US/docs/Web/SVG/Reference/Attribute/d),
[`fill-rule`](https://developer.mozilla.org/en-US/docs/Web/SVG/Reference/Attribute/fill-rule)), and SVG's
[notes for implementers](https://www.w3.org/TR/SVG2/implnote.html) say how an arc's middle is found from its two ends. **Taken:** both,
as they are. Qt Quick's [`Image`](https://doc.qt.io/qt-6/qml-qtquick-image.html) draws a scalable file once at its `sourceSize` and warns
that drawing it is slow beside showing a picture. **Taken:** a picture for each size in pixels, kept. Flutter's
[`Icon`](https://api.flutter.dev/flutter/widgets/Icon-class.html) is a glyph of a font, drawn by what draws text. **Not taken:** a set
would have to come as a font, and a mark of two colours could not be one. (A set that is a font
already: the next part.)

### A font of its own

Where a set comes as a font, or where a package brings one for its texts, the font is a file of the package, and an app says nothing of it. It is
kind C again: `glyphs` has the icons, a letter each, `glyphs/web` and `glyphs/native` the halves, and `glyphs/font` the file. That one is a package
of its own because a file is read by C: so a page takes none, and only who gives the bytes allows it.

**`scripts/outside/glyphs/src/set.velt`**
```ts
export const ring: Glyph = { code: "\u{E005}" };
```

A package's files lie in `src/assets`, and it asks for them by its own name:

**`scripts/outside/glyphs-font/src/lib.velt`**
```ts
import { packageAssets } from "velvet/files";

/** The font's file, src/assets/marks.ttf. */
export async function font(): Promise<u8[]> {
  return await packageAssets("glyphs/font").read("marks.ttf");
}
```

A window adds the font by its bytes, under a name that the package gives, its own: `addFontBytes(bytes, family)`. What the font calls itself is no
matter, so two packages with fonts of one name don't meet. The first icon asks for it; until it is there the box is empty and as large.

**`scripts/outside/glyphs-native/src/lib.velt`**
```tsx
// The font, once for the program: asked for by the first icon that is made.
const there = signal<bool>(false);
let asked = false;

async function ask(): Promise<void> {
  try {
    there.value = await addFontBytes(await font(), FAMILY);
    if (!there.value) {
      console.error("glyphs: marks.ttf is no font here: its icons stay empty");
    }
  } catch (e) {
    console.error(`glyphs: its icons stay empty: ${(e as Error).message}`);
  }
}
```

```tsx
// A letter as large as its box, in the colour of the text around it and in nothing else like it: not slanted, no line under it, and no larger where the
// person wants larger text, for its box isn't either. Until the font is there the box is empty and as large, so nothing moves.
export const Icon = component<GlyphProps>(({ props }) => {
  if (!asked) {
    asked = true;
    const _ = ask();
  }
  return () => (
    <view silent style={{ width: props.size, height: props.size }}>
      {there.value && (
        <text
          style={{
            fontFamily: FAMILY,
            fontSize: props.size,
            fontWeight: 400,
            lineHeight: 1,
            italic: false,
            underline: false,
            strikethrough: false,
            textSizeMost: 1,
            textWrap: "nowrap",
          }}
        >
          {props.glyph.code}
        </text>
      )}
    </view>
  );
});
```

A page fetches it by a rule, which the app puts into a `<style>` once, with the address where its server gives the file:

**`scripts/outside/glyphs-web/src/lib.velt`**
```ts
export function face(address: string): string {
  // (What is encoded already stays as it is.)
  const at = address
    .split("%")
    .map((part) => encodeURI(part))
    .join("%")
    .replaceAll("(", "%28")
    .replaceAll(")", "%29")
    .replaceAll("'", "%27");
  return `@font-face { font-family: ${FAMILY}; src: url(${at}); font-display: block; }`;
}
```

**`scripts/outside/app/src/glyph-font.velt`**
```ts
async function marks(): Promise<Response> {
  return new Response(await font(), {
    headers: { "content-type": "font/ttf", "cache-control": "max-age=86400" },
  });
}
```

- **Several files of one family** (regular, bold, slanted): `addFontBytes` once for each, with the same name. What a font says of its weight and
  its slope is its place, and `fontWeight` and `italic` choose among them. A variable font is all of its weights.
- **Letters for icons** are those that Unicode leaves free (from `\u{E000}` on), not the words that some fonts turn into a picture: a word would be
  seen until the font is there, and read out. Keep the icon `silent`, or `aria-hidden`; the button it stands on has the name.
- **Sharp edges:** let a font for icons count its size in parts that the drawing's box divides (960 for a box of 24), and let all of a letter lie above
  the line. Then an edge that is whole in the drawing is whole on the screen, at every size that is a multiple of the box.
- **How long a browser keeps the file:** a day here, for the address stays the same when the package's next version has one more icon. Give it a year
  only at an address that changes with the file, by a version or a sum of its bytes.
- **A file that is slow or missing:** in a page `block` shows nothing for some seconds, and then the sign that the browser has for a letter of no font,
  until the file comes. In a window the box stays empty, and the log says why.
- **An icon's size is its own.** It doesn't grow with the person's text size, as its box doesn't: who wants that makes `size` larger.
- **Which files:** `.ttf` and `.otf`, and in a window `.ttc` too. A `.woff2` is for pages alone: a window doesn't read it. Bring as small a font as your icons need: all of it goes into the app.
- **The font's licence**, where it is somebody else's, goes with the package: `export const needs = { notices: [{ title: "…", file: "…" }] };` in
  `src/app.needs.velt`, and a packed app has it among its notices.

**How others do it.** In Flutter a [package's font](https://docs.flutter.dev/cookbook/design/package-fonts) is listed by the app, and an
[icon](https://api.flutter.dev/flutter/widgets/IconData-class.html) is a letter, a family and a package. **Taken:** the letter as a constant, and the
package's name for the family. **Not taken:** the app's list. [.NET MAUI](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/fonts) lets
who adds a font name it. **Taken.** [Expo's](https://docs.expo.dev/develop/user-interface/fonts/) icons are invisible until their font is there.
**Taken**, with their place kept. [Material Symbols](https://developers.google.com/fonts/docs/material_symbols) are words that the font turns into pictures.
**Not taken**, as said above. A page's [`font-display`](https://developer.mozilla.org/en-US/docs/Web/CSS/Reference/At-rules/@font-face/font-display) says what is shown before. **Taken:** `block`, nothing at first and the browser's own sign after some seconds.

## D. Something the system knows, with C of its own

A package can bring C that asks the system: here how much memory the computer has. (Velt's std knows that too, which is how the trial tells whether
the answer is right; yours will ask what it doesn't.) It is built as kind C, three packages: what is shared
(the type, the words and a component without tags), a window's half with the C, a page's half with none. The C has one function for all systems in
its header, a file that is the same everywhere, and a file for each system:

**`scripts/outside/machine-native/package.velt`**
```ts
import type { Package } from "velt/package";

export const pkg: Package = {
  name: "machine/native",
  version: "1.0.0",
  // Where there is no C, for a window in a browser, another file with the same exports.
  imports: { "#asked": { js: "./src/asked-in-browser.velt", default: "./src/asked.velt" } },
  dependencies: {
    "machine": "^1.0.0",
  },
  native: {
    c: {
      // The name is the library's, for everybody's program: take one that nobody else would.
      machine_about: {
        headers: ["native/about.h"],
        // What is the same everywhere. There has to be such a file; each system adds its own.
        sources: ["native/about.c"],
        platforms: {
          darwin: { sources: ["native/mac/bytes.c"] },
          linux: { sources: ["native/linux/bytes.c"] },
          win32: { sources: ["native/win/bytes.c"] },
        },
      },
    },
    // Published built for each of these, by whichever of them the author sits at.
    targets: ["aarch64-apple-darwin", "x86_64-unknown-linux-gnu", "x86_64-pc-windows-msvc"],
  },
};
```

**`scripts/outside/machine-native/native/about.h`**
```c
// machine/native: what its Velt asks of C.
#ifndef MACHINE_ABOUT_H
#define MACHINE_ABOUT_H

// How much memory the computer has, in GB; 0: the system didn't say.
double machine_about_gigabytes(void);

#endif
```

**`scripts/outside/machine-native/native/bytes.h`**
```c
// machine/native: what each system's own file gives to the shared one.
#include <stdint.h>

// Bytes of memory; 0: the system didn't say.
int64_t machine_about_bytes(void);
```

**`scripts/outside/machine-native/native/about.c`**
```c
#include "about.h"
#include "bytes.h"

double machine_about_gigabytes(void) { return (double)machine_about_bytes() / (1024.0 * 1024.0 * 1024.0); }
```

**`scripts/outside/machine-native/native/linux/bytes.c`**
```c
#include "../bytes.h"
#include <unistd.h>

int64_t machine_about_bytes(void) {
  long pages = sysconf(_SC_PHYS_PAGES), size = sysconf(_SC_PAGESIZE);
  return pages > 0 && size > 0 ? (int64_t)pages * size : 0;
}
```

In `machine-native` the manifest stands at the top, `about.h`, `about.c` and `bytes.h` in `native`, each system's `bytes.c` in `native/linux`, `native/mac` and
`native/win`, and the Velt files in `src`.

Its Velt declares the function, and is the only file that is `unsafe`. The declaration is compared with the header: one that says `f32` for the C's
`double` is an error that names the right type. A window in a browser has no C, so there another file with the same exports stands in, chosen by `imports` in the manifest above:

**`scripts/outside/machine-native/src/asked.velt`**
```ts
declare c("machine_about") function machine_about_gigabytes(): f64;

/** How much memory the computer has, in GB; null: the system didn't say. */
export function memory(): number | null {
  // SAFETY: it takes nothing and gives a number.
  const said = unsafe { machine_about_gigabytes() };
  return said === 0.0 ? null : said;
}
```

**`scripts/outside/machine-native/src/asked-in-browser.velt`**
```ts
/** A window in a browser: there is no C of ours to ask, and the browser doesn't say. */
export function memory(): number | null {
  return null;
}
```

What an app imports puts the two together, and is the same wherever the window is:

**`scripts/outside/machine-native/src/lib.velt`**
```ts
import { memory } from "#asked";
import type { Machine } from "machine";

/** What the system says of the computer that the window is on. */
export function machine(): Machine {
  return { processors: navigator.hardwareConcurrency, memory: memory() };
}
```

The page's half asks the browser. On a server the honest answer is "nothing is known": a server has processors too, but they aren't the reader's.

**`scripts/outside/machine-web/src/page.velt`**
```ts
import type { Machine } from "machine";

/** (How much memory there is, not every browser says.) */
export function asked(): Machine {
  return { processors: navigator.hardwareConcurrency, memory: null };
}
```

So the shared component asks only once it is shown, which on a server it never is. What the server writes and what a page finds are then the same
words, and the page's own answer comes after:

**`scripts/outside/machine/src/lib.velt`**
```tsx
import { component } from "velvet/core";

/** What is known of the computer that somebody sits at. Null: nobody can say it there. */
export type Machine = {
  processors: number | null;
  /** In GB. */
  memory: number | null;
};

export function words(of: Machine | null): string {
  const processors = of?.processors ?? null;
  const memory = of?.memory ?? null;
  const known = [
    processors === null ? "" : `${processors} processors`,
    memory === null ? "" : `${memory.toFixed(1)} GB of memory`,
  ].filter((part) => part !== "");
  return known.length === 0 ? "a machine of which nothing is known" : known.join(", ");
}

/**
 * Says it in words. `ask`: `machine` of `machine/web` or of `machine/native`. It is asked once this is shown, so never on a server: what a server writes
 * and what a page finds there are the same words, and the page's own answer comes after.
 */
export const AboutMachine = component<{ ask: () => Machine }>(({ props, signal, onMounted }) => {
  const found = signal<Machine | null>(null);
  onMounted(() => {
    found.value = props.ask();
  });
  return () => <>{words(found.value)}</>;
});
```

(`words` makes the sentence; `null` is "nothing is known". All the files are in `scripts/outside/machine`, `machine-web` and `machine-native`.)

An app takes the shared component and hands it the half of its target: `machine` itself, not what it gives. In a window:

**`scripts/outside/app/src/machine-window.velt`**
```tsx
import { AboutMachine, words } from "machine";
import { machine } from "machine/native";
```

```tsx
  const stage = new Stage(320.0, 40.0, 1.0, () => <view><AboutMachine ask={machine} /></view>);
```

On a page, which a server may have written, the same with the other half:

**`scripts/outside/app/src/page.velt`**
```tsx
import { AboutMachine } from "machine";
import { machine } from "machine/web";
```

```tsx
      <p id="machine"><AboutMachine ask={machine} /></p>
```

In a window it stands in a `<view>`, not in a `<text>`, which takes text and other `<text>`s and no component.

What to know before you publish one:

- **One machine is enough.** `velt publish` builds the C for each of the `targets`, whichever of them you sit at, and who uses the package on one of
  them needs no C compiler. This one is published for a Mac, Linux and Windows from Linux. It is C that needs the system's ordinary headers alone. That
  it builds doesn't say that it works: this one was run on Linux alone. Running yours on each is on you, by hand or with a service that has machines of
  all three.
- **Who uses it has to allow it**, by name: `allowNative: ["machine/native"]` in the app. Without that the install stops and says so. An app for the web
  names `machine/web` alone and allows nothing.
- **`targets` are the systems you build for, not the only ones it runs on.** For any other the C is built from your sources, which are published too, when an
  app is. So give each system its file, and name in `targets` those you want to spare your users the building.
- **A system for which you have no file** is told only when an app is built, in the linker's words ("undefined reference to `machine_about_bytes`"):
  neither the install nor `velt check` tells. Say in your README which systems there are.
- **A page's two files.** `machine/web` names its page's and its server's file by the condition `browser`, as Velvet's own packages do. Velt warns that
  this one is never chosen, and takes the server's: the page's script, which has it, isn't built by Velt yet.

### Where a person is asked first

A microphone, a camera or the contacts are a person's to give. Three have a say, in this order: the package says what it wishes for, the app says
why, and the person answers when it is used. `scripts/outside/microphones` is such a package, with its C as above, and `hears` an app that has it.

**The package wishes.** `src/app.needs.velt` is data, which the packer reads and nothing imports. `"optional"`: the package does without it;
`"required"`: it can't. It gives no reason: that is a sentence a person reads, so it is the app's.

**`scripts/outside/microphones/src/app.needs.velt`**
```ts
export const needs = { permissions: { microphone: "optional" } };
```

The names are `camera`, `microphone`, `location`, `photos`, `contacts`, `calendar`, `bluetooth`, `localNetwork` and `notifications`. Whoever needs
another asks for it in Velvet's repository, with what each system wants for it.

**The app answers,** in its `app.config.velt`. A sentence is its yes, and is what a Mac and an iPhone show; `false` leaves the microphone out.
With neither the app isn't packed, and the packer says which package asks and what to write.

**`scripts/outside/hears/app.config.velt`**
```ts
  permissions: { microphone: "To record what you say on a note." },
```

**The package looks before it asks.** `appAllows` of `velvet/platform` says whether the app said yes. When it didn't, show no button and ask nobody:
an iPhone ends a program that asks without a reason. While you work on an app it says yes to all. An `index.html` of your own says so with
`<meta name="velvet.allows" content="*">`, which the packer puts the app's own list in place of.

**`scripts/outside/microphones/src/lib.velt`**
```ts
import { appAllows } from "velvet/platform";

declare c("microphones_count") function microphones_count(): i32;

/**
 * How many microphones the computer has. Null: the app said that it wants none, so show nothing that would use one. None is opened, and nobody is asked:
 * that comes when somebody presses a button to record.
 */
export function microphones(): number | null {
  if (!appAllows("microphone")) {
    return null;
  }
  // SAFETY: it takes nothing and gives a number.
  return unsafe { microphones_count() };
}
```

- **It is a hint for what to show, and protects nothing.** The app's yes isn't the person's: the system asks them at the first use, and they may say
  no, then or later. Take that as an ordinary answer, and never ask at the start or when a package is imported.
- **Under `velt dev` and `velt run` it is always true,** for nobody packed the app. Try the other answer with a packed copy.
- **On a phone it comes with the phones:** an app that is packed for one today says no. A window in a page knows it.
- There is no function of Velvet's yet that asks the person. The package's own C does it, by what each system has for it.
- **What the systems do with the answer.** A Mac and an iPhone get the sentence, and a Mac's app the right that goes with it. Android gets the
  permission, without the sentence. Windows and Linux are told nothing: there the person's own settings decide, where there are any.

`scripts/outside/asks.sh` packs the app with each of the three answers and starts it. (Linux and a Mac have run it, Windows not yet.)

**How others do it.** With [Expo](https://docs.expo.dev/guides/permissions/) a library adds its permissions by itself, with a ready sentence, and
[Android](https://developer.android.com/build/manage-manifests) lays the libraries' into the app's; an app takes out what it doesn't want. **Not
taken:** here nothing comes in without the app's word. **Taken:** each shows where it came from. [.NET
MAUI](https://learn.microsoft.com/en-us/dotnet/maui/platform-integration/appmodel/permissions) throws where an app forgot to declare one. **Not
taken:** the packer says it, before anybody has the app. [Android's advice](https://developer.android.com/training/permissions/requesting) is to ask at the moment of use,
and to go on without it after a no. **Taken.**

## What an app's author writes

The packages by version, and the half for the target:

**`scripts/outside/app/src/trip.velt`**
```tsx
import { component } from "velvet/web";
import { Caption } from "caption";
import { Icon } from "icons/web";
import { kite } from "icons/kite";

export const Trip = component<{}>(() => () => (
  <main>
    <Caption title="Fly & land" mark={() => <Icon shape={kite} size={20} />} />
  </main>
));
```

In a window the same `Caption` and the same `kite`, with the other half:

**`scripts/outside/app/src/window.velt`**
```tsx
import { Caption } from "caption";
import { Icon } from "icons/native";
import { kite } from "icons/kite";
```

```tsx
      <Caption title="Fly" mark={() => <Icon shape={kite} size={20} />} />
```

As long as the package isn't published, an app in the folder beside it names it by where it lies, in place of a version: `"caption": { path: "../caption" }`
under `dependencies`. A change in the package is in the app's next `velt run`.

A file's JSX is its package's (`jsx.importSource`), unless its first line says another: an app with a page and a window in one package writes
`/** @jsxImportSource velvet/native */` at the top of the window's files.

## Trying it before there is an app

A component is a function of its props and of where it writes, so a few lines show what it gives. For a page and a server, its HTML as a text:

**`scripts/outside/app/src/pick.velt`**
```ts
  const out = new ServerOut(new Request("http://localhost/"), new AbortController().signal);
  return await pageText((to) => Trips({ chosen: new Signal<string | null>(chosen, false) }, to), out);
```

For a window, a stage that is never shown: `frame()` lays it out, `dump()` is the tree of its elements and `heard()` what assistive technology
is told; keys and presses go in by `keyDown` and `act`:

**`scripts/outside/app/src/pick-window.velt`**
```tsx
    stage.frame();
    const first = stage.dump();
    if (!first.includes("text(Trip: nothing)")) throw new Error(`Nothing is chosen, and it shows: ${first}`);
    after(() => stage.keyDown(Key.Down, false, 0));
    const boat = after(() => stage.keyDown(Key.Enter, false, 0));
```

An element of the package's own paints, which no tree of elements shows. Its test is the package's own (`tests/`, run by `velt test` in
its folder) and looks at the pixels of such a stage: a renderer draws the stage's scene into a texture, and the texture is read.

**`scripts/outside/outlines-native/tests/mark.test.velt`**
```ts
  at(x: i64, y: i64): string {
    flush();
    this.stage.frame();
    this.#renderer.render(this.stage.scene, this.#target, WHITE);
    const bytes = this.#target.read();
    const i = (24 * y + x) * 4;
    return `${bytes[i]} ${bytes[i + 1]} ${bytes[i + 2]}`;
  }
```

```tsx
    const l = new Looked(() => (
      <view style={{ width: 24, height: 24, color: rgb(0xff0000) }}>
        <Icon outline={plus} size={24} />
      </view>
    ));
    // The plus: its middle is ink, its corner paper.
    try {
      expect([l.at(12, 12), l.at(1, 1)]).toEqual(["255 0 0", "255 255 255"]);
    } finally {
      l.end();
    }
```

Such a test needs a graphics card, and a machine for checks often has none. There it is left out and says so, each time: one that is
left out without a word looks like one that passed. (Velvet's own trial has a card, counts the tests that were left out, and fails on
one.)

```ts
function drawn(name: string, test: () => void): void {
  it(name, () => {
    if (!hasGpu()) {
      console.log(`skipped (no GPU) ${name}`);
      return;
    }
    test();
  });
}
```

What the tests alone need (`velvet/gpu`, `velvet/scene` and `velvet/reactive`) stands under `devDependencies`. The tests themselves
stay with the author: what is published is the manifest and `src`.

**`scripts/outside/outlines-native/package.velt`**
```ts
  devDependencies: {
    "velvet/gpu": "^0.1.0",
    "velvet/reactive": "^0.1.0",
    "velvet/scene": "^0.1.0",
  },
```

## Before you publish

```sh
velt install    # in the package's folder: what it names is fetched, by version
velt check      # its types, its tests' too
velt publish    # to the registry that $VELT_REGISTRY names; a folder will do for a trial
```


- Name each of Velvet's packages you import, by the lowest version you tested with (`^0.1.0`).
- Check the refusals too: a file that must not compile, with the error you expect. `scripts/outside/app/wrong` has seven, each with the words
  of its error in its first line.
- A package for a window names `allowNative` as `velvet/native` does; one of kind A or for a page names none, and an app that takes it fetches no
  native library.
