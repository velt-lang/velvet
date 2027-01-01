# Writing a package for Velvet

A package adds components to Velvet without a change to Velvet. There are three kinds, and the only question that tells them apart is: **does it
write a tag?** A tag belongs to one target (`<span>` to a page and a server, `<view>` to a window), so a file with a tag is for that target.

| Kind | It imports | `jsx.importSource` | It stands |
|---|---|---|---|
| A. No tag of its own | `velvet/core` | `velvet/core` | in a window, a page and a server's HTML |
| B. For one target | `velvet/web`, `velvet/web/page` or `velvet/native` | that target's | there alone; elsewhere it is an error while one types |
| C. One thing, a half for each target | each half its target's | each half its own | the app names the half: `icons/web`, `icons/native` |

Every piece of code here is a file of `scripts/outside`, which `scripts/outside-test.sh --packages` publishes to a folder, installs by version and
runs; `scripts/outside/guide.pl` fails when this page and those files differ.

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
  allowNative: ["velvet/gpu", "velvet/platform", "velvet/text"],
  dependencies: {
    "icons": "^1.0.0",
    "velvet/native": "^0.1.0",
  },
};
```

An element of one's own is a class that extends `Custom`: it is given its attributes by name and paints into its box. A `Tag` with the package's
name in it makes it known, and a component with the shared props is what an app sees. (`silent`: assistive technology isn't told of it; the
caption beside it says what it is.)

**`scripts/outside/icons-native/src/lib.velt`**
```ts
class Mark extends Custom {
  #image: Image | null = null;

  constructor(place: Place) {
    super(place);
  }

  override set(name: string, value: any): bool {
    if (name !== "shape") return false;
    this.#image?.dispose();
    this.#image = value === undefined ? null : coverage(value as Shape);
    return true;
  }

  override paint(on: Painting): void {
    const image = this.#image;
    if (image === null) return;
    const tint = elements.color(this.place.id);
    on.scene.image(image, on.x, on.y, on.width, on.height, { tint });
  }

  override end(): void {
    this.#image?.dispose();
  }
}

const MARK = new Tag("icons-mark", (place: Place) => new Mark(place));

export const Icon = component<IconProps>(({ props }) => () => {
  const style: Style = { width: props.size, height: props.size };
  return customElement(MARK, ["style", "shape", "silent"], [style, props.shape, true], [], null);
});
```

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

A file's JSX is its package's (`jsx.importSource`), unless its first line says another: an app with a page and a window in one package writes
`/** @jsxImportSource velvet/native */` at the top of the window's files.

## Before you publish

- Name each of Velvet's packages you import, by the lowest version you tested with (`^0.1.0`).
- Check the refusals too: a file that must not compile, with the error you expect. `scripts/outside/app/wrong` has six, each with the words
  of its error in its first line.
- A package for a window names `allowNative` as `velvet/native` does; one of kind A or for a page names none, and an app that takes it fetches no
  native library.
