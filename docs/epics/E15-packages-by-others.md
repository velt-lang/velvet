# E15 · Packages that extend Velvet

**Can someone publish an icon package?** Yes for a page today, and a
window can show a glyph if the app supplies a font on disk. To install
one package and use the same icon in a window, in HTML and on the page
that takes it over, we still need typed SVG tags, a window drawing
primitive and a way for a package to bring files. This is the plan for
those parts and for proving them from outside Velvet.

## Three packages an author can write

Use the [framework's imports](../framework/README.md#which-import-for-what). The versions below
illustrate an author targeting the 0.7 line. Each manifest is a separate `package.velt`. The app names
its direct dependencies by version too and sets `jsx.importSource` for its target. Keep the native app's
`allowNative` list explicit as in `apps/hello`.

### A · On every target

Give the package the core alone. Here a shared caption decides what text to show. The caller supplies
the mark. The package can gain signals, a store or behaviour without gaining a single tag.

```ts
import type { Package } from "velt/package";

export const pkg: Package = {
  name: "caption", version: "1.0.0",
  jsx: { importSource: "velvet/core" },
  dependencies: { "velvet/core": "^0.7.0" },
};
```

```tsx
// caption/src/lib.velt
import { component, type Child } from "velvet/core";

type Props = { title: string; mark: () => Child };
export const Caption = component<Props>(({ props }) => () => (
  <>{props.mark()} {props.title}</>
));
```

```tsx
// In a window. The same Caption stands on a page and on a server.
import { component } from "velvet/native";
import { Caption } from "caption";

export const Saved = component<{}>(() => () => (
  <Caption title="Saved" mark={() => <text>+</text>} />
));
```

A `<text>` or a `<span>` in the package itself is a type error. The core has no intrinsic tags. Call the
prop during render so it sees changes.

### B · On one target

Declare exactly what the component uses. This one needs the live page's root. A component that only
needs HTML imports `component` from `velvet/web` instead and also works on the server.

```ts
import type { Package } from "velt/package";

export const pkg: Package = {
  name: "root-label", version: "1.0.0",
  jsx: { importSource: "velvet/web" },
  dependencies: { "velvet/web": "^0.7.0" },
};
```

```tsx
// root-label/src/lib.velt
import { component } from "velvet/web/page";

export const RootLabel = component<{}>(({ root }) => () => (
  <span>{root.tagName}</span>
));
```

```tsx
// In the page's entry
import { component } from "velvet/web/page";
import { RootLabel } from "root-label";

export const Details = component<{}>(() => () => <RootLabel />);
```

A direct `<RootLabel />` inside a component for both web targets, a server or a window must fail while
checking. The page alone supplies `root`. Likewise a window view made with `velvet/native` cannot be a
web tag. A value already widened to `Child` can pass through a slot. At display time the check must name
the element, its target and the one trying to show it, before writing any of it.

**Require the caller to choose the fallback.** Give shared code a
required render prop as in A. The page can pass `() => <RootLabel />`,
the window `() => <text>Window</text>`, the server `() => "Document"`.
To opt out the caller must say so, for example `() => null`. For takeover, start with the
same fallback on server and page and switch to page-only content
after mounting. Keep a window's own imports out of the web entries.

### C · One contract, two implementations

Publish one set of shapes with two explicitly named entries. `icons/web` runs on a page and on a server.
`icons/native` runs in a window. The two entries use their own JSX source, as a file may do inside a
package. Only the prop and shape types must agree. Each component keeps the exact type of its own
target.

```ts
import type { Package } from "velt/package";

export const pkg: Package = {
  name: "icons", version: "1.0.0",
  dependencies: { "velvet/web": "^0.7.0", "velvet/native": "^0.7.0" },
};
```

```ts
// icons/src/lib.velt
export type Shape = { readonly d: string };
export type IconProps = { shape: Shape; size: number };
```

```ts
// icons/src/kite.velt
import type { Shape } from "./lib";
export const kite: Shape = { d: "M12 1 L21 9 L12 23 L3 9 Z" };
```

The two bodies below show proposed additions. The browser already creates nodes in the SVG namespace.
The shared HTML `Tags` type still needs `svg` and `path`. The window needs `pathIcon`.

```tsx
/** @jsxImportSource velvet/web */
// icons/src/web.velt
import { component } from "velvet/web";
import type { IconProps } from "./lib";

export const Icon = component<IconProps>(({ props }) => () => (
  <svg width={props.size} height={props.size} viewBox="0 0 24 24" aria-hidden="true">
    <path d={props.shape.d} fill="currentColor" />
  </svg>
));
```

```tsx
/** @jsxImportSource velvet/native */
// icons/src/native.velt
import { component } from "velvet/native";
import type { IconProps } from "./lib";

export const Icon = component<IconProps>(({ props }) => () => (
  <pathIcon d={props.shape.d} size={props.size} silent />
));
```

```tsx
// Web app, including its server. For a window change the first
// two imports to velvet/native and icons/native.
import { component } from "velvet/web";
import { Icon } from "icons/web";
import { kite } from "icons/kite";
import { Caption } from "caption";

export const Trip = component<{}>(() => () => (
  <Caption title="Fly" mark={() => <Icon shape={kite} size={20} />} />
));
```

Checking must reject the opposite entry and a missing shape or a size given as text. The caption carries
the accessible name. An icon-only button needs its own label. A decorative path is never a second stop
for a screen reader.

## Who chooses

**Choose at the entry.** A reader sees the dependency and the checker
knows its target. The `#half` condition of `velvet/web` separates
`browser` from `default`. The latter covers a server and a window.
Even a script can be a server. A single import that selected all three
needs a coming Velt with a target choice carried through imports
of dependencies, understood equally by the editor, checker, builder
and packer. It would have to reject a missing half and compare shared
props without erasing the difference between the two renderers.

**Pass the small piece of UI in.** A required typed prop is enough for
one mark. A named `Define.Slot` suits optional decoration or repeated
rows. A shared lookup by name would need registration per app and per
server request, a missing-name rule and a way to discard unused entries.
Avoid a global catalogue, and keep the core free of icon names. Even one
spread of an `any` or a field set by name through it can make the whole
program larger. If a family of controls needs the same marks, pass a
small record of typed functions with fixed fields.

**Keep native work behind the native entry.** The installed dependency
graph and the code reached by an entry differ. Verify both. Neither the
page nor its server should need the window's C build, its permissions
or its libraries. Put additional C in a separate native dependency
imported only from the window half. Prove isolation before endorsing
the single manifest above. If unused native dependencies still build, record that as a blocker.
Keep the entry names if separate published units prove necessary.
Never make a web app author install a window toolchain.

## Files that come with a package

Keep [the app's files](E15-packaging.md#how-it-finds-its-files) and `assets()` unchanged. Use the
package names already reserved under `assets`. Give each package a view of its own files through the
existing `Files` interface.

* Publish the bytes in `src/assets/`. For a package with files, propose
  an explicit list in its `needs.velt` (E15, app settings), for example
  `files: ["fonts/marks.ttf", "pictures/pin.png", "sounds/tap.wav"]`.
  Carry this literal alongside the manifest in the registry. Check a
  downloaded archive, including the bytes. If publishing omits the
  declaration or non-source files, that part needs a coming Velt.
  Read declarations as data. Never execute a dependency to discover files.
* Resolve once per target from the lock and the entries in use, including
  indirect dependencies. `velt pack --plan` should print the package,
  exact version, source, destination, size and digest of each declared
  file. Copy only those entries. Treat the list as a promise to ship
  the lot. Put optional large sets in separate imports with separate
  packages. Inline icon paths need no files at all.
* Use the logical key `(package name, exact version, relative name)`.
  For example, `assets/chimes/1.2.0/sounds/tap.wav` and
  `assets/chimes/2.0.0/sounds/tap.wav` can coexist. Encode each part
  of the package identity reversibly for disk and URL, including a slash
  within a package name. Share identical resolved copies. Reject the
  same identity with different contents. Never choose the newest at run
  time. Reject an app folder occupying a reserved name, duplicate names
  after normalisation or case folding, absolute names, escapes and links
  out of the package. Report both origins on a clash.
* For the first version let the package give its own exact identity as
  literals. Check them against its manifest in the package's release test. Keep the two
  strings in one private helper. No call site passes a checkout path.
  An automatic identity tied to the importing module needs a coming Velt.

```ts
// Proposed in velvet/files. In chimes, which depends on velvet/files.
import { packageAssets } from "velvet/files";

export async function tap(): Promise<u8[]> {
  return await packageAssets("chimes", "1.2.0").read("sounds/tap.wav");
}
```

A missing package or file reports the key and target. The key separates names. It grants no secrecy.
Anything sent to a page is public.

| Where | How the same key reaches the bytes |
|---|---|
| Checkout and `velt dev` | Make the same index beside the development program from resolved package roots. Map to the originals, watch declarations and bytes, invalidate changed reads and refresh the page's list. A changed working directory has no effect. |
| Windows, Linux, macOS | Under the app's packaged asset root beside the program, in `../share/assets` or in `../Resources/assets` respectively. Test after moving the folder. |
| iOS and Android | Put the index and bytes into bundle resources and Android assets respectively. The host opens a resource and serves a range of bytes, including from a compressed asset. Never require a disk path or extract to a writable folder. |
| Browser | Extend the existing `assets.json` list. Resolve relative to the deployed app base, fetch only on read and version changed URLs by digest. Test under a subdirectory. |
| Server | Use its own packed index for server reads. For markup use the public URL from the page's index. Refuse a server-only key there. A request never changes the next request's base. |

Propose `addFontBytes(bytes)` in `velvet/text` beside `addFont(path)`. Read the bytes once before laying
out text, retain them as long as the face uses them and return a face handle scoped to the package and
version. Two fonts with the same internal family must stay distinct. Feed images and sounds to their
byte readers too. On the web use the indexed URL for a font face with a unique family alias. This also
supports existing icon fonts. A supplied font costs its full file size unless its author subsets it.

## Sharp marks in a window

Start with **one filled path**, in a square of 24 units. The author normalises other view boxes and
expands strokes before publication. Accept absolute moves, lines, quadratic and cubic curves and close
(`M L Q C Z`), multiple contours and non-zero winding for holes. Reject invalid coordinates, unsupported
commands and excessive input with the shape and offset. No XML reader, CSS, external references, filters
or animation. Web writes the same validated path as an escaped attribute and inherits `currentColor`.

In a window, inherit the resolved text colour. Lay out a square in points. Parse once per distinct path
and rasterise coverage at the actual device pixel size into the scene's mask atlas. Flatten curves to
within a quarter pixel at that scale. Key the mask by geometry, physical size and fill rule. Tint at
draw time like a glyph. Changing theme uses the same mask. Changing scale or size asks for a fresh one.
Keep the cache bounded, honour eviction and rebuild on device loss. Thousands of repeats should share a
mask and adjacent marks on the same atlas page should batch. Count uploads and draws, including a cold
frame and a scroll after warming up.

Give each shape one small module and one named export. Never import a table of all names, scan a folder
at startup or register every path on import. A game that chooses among three marks at run time imports
those three. This makes unused marks removable even without a font subsetter.

## The promise to authors

Support documented component, context, props, slot, state and data APIs of `velvet/core`, the target
entries above and their documented JSX and file APIs for the compatible release line. Reserve
`velvet/core/target` for implementers working in step with the core. Its name is importable, its helpers
can change. Keep `core/stays`, the HTML writer, generated runtimes, private `#` names and source paths
out of author code. Publish the supported list and check the examples against it before changing a
signature.

Declare each direct import's owning package with a compatible range in `dependencies`. Use the lowest
version with the required feature. `^0.7.0` means the 0.7 line in these examples. Test at that floor and
at the latest compatible release. Require one compatible core for an app's component tree. Fail
resolution with both dependency paths if ranges cannot meet. Two versions of a resource package may
coexist without creating two cores.

## How others do it

* .NET MAUI selects [files and folders per target](https://learn.microsoft.com/en-us/dotnet/maui/platform-integration/configure-multi-targeting?view=net-maui-10.0).
  Its [handlers](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/handlers/?view=net-maui-10.0)
  map shared controls to native views. [Fonts](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/fonts?view=net-maui-10.0)
  and [images](https://learn.microsoft.com/en-us/dotnet/maui/user-interface/images/images?view=net-maui-10.0)
  are build items. Take the explicit file inventory. For one mark two
  small components suffice without a handler registry.
* React Native resolves [platform file endings](https://reactnative.dev/docs/platform-specific-code)
  and [links native libraries automatically](https://reactnative.dev/docs/linking-libraries-ios).
  [Vector icons in Expo](https://docs.expo.dev/guides/icons/) can come
  from an icon font. Keep the easy install and support fonts, but choose
  the renderer explicitly since both web and window can run on one OS.
* Flutter [separates plugin interfaces and implementations](https://docs.flutter.dev/packages-and-plugins/developing-packages#federated-plugins)
  and [qualifies fonts by package](https://docs.flutter.dev/cookbook/design/package-fonts).
  Release builds can [drop unused icon glyphs](https://api.flutter.dev/flutter/widgets/IconData-class.html)
  from statically known references. Keep the shared contract and
  package identity. Separate path exports give us a smaller first step.
* Kotlin's [expect and actual](https://kotlinlang.org/docs/multiplatform/multiplatform-expect-actual.html)
  match declarations at compile time. Compose generates
  [resource accessors](https://kotlinlang.org/docs/multiplatform/compose-multiplatform-resources-usage.html).
  Check one set of props against each target. Start with a file index
  so a package needs no source generator.
* On the web, [individual inline SVG imports](https://lucide.dev/guide/react/getting-started)
  inherit colour and allow tree shaking. A [dynamic catalogue](https://lucide.dev/guide/react/advanced/dynamic-icon-component)
  can involve every module at build time. Take the individual imports.

## The proof from outside

From an empty directory publish `caption`, `root-label` and `icons` to a local registry with the Velvet
packages. Use an app with three entries and only versioned dependencies. Resolve from a fresh cache,
away from the workspace, with no local override or source checkout on the search path. Pack, move the
result and run it without registry access. Supply only our own drawings. Use separate app entries with
only the window authorising native libraries.

1. Check all three positive entries. Keep negative examples for a
   core tag, a page-only component in shared HTML, each wrong icon
   entry, the absent render prop and an ill-typed shape. Check the
   diagnostic location. Pass a foreign element through `Child` and
   check both target names and no partial output.
2. In a window compare contours, holes, colour and size at two display
   scales. Recolour without another upload. Repeat a mark thousands of
   times and force atlas eviction with distinct ones. On the server
   check escaped attributes, path and label. In the browser check
   the SVG namespace, the same nodes surviving takeover, a fresh
   mount and an update. Show the root label only after mounting.
3. Give the native half a trial-only C dependency. Show its result in
   the window. Make its compilation fail deliberately in a fresh copy.
   The window must then fail and the page and server still build on a
   host without the window SDK. Inspect the dependency, compiler and
   link records as well as shipped files.
4. Publish two versions of A with test files with different bytes at
   the same name. Reach one indirectly. Check each byte sequence under
   development and after packing, a changed file, a missing declaration,
   a name clash and a phone reader with no disk path. Check fonts with
   the same family. Run the page below a URL prefix.
5. Publish 51 distinct path modules. Build the **same release app**
   with zero, one and fifty imports, on each target. Keep the compiler,
   settings and unrelated files fixed. Record executable bytes, page
   script raw and compressed, HTML bytes and packed assets separately.
   Report the first icon's cost and the delta for 49 more in bytes. Check for
   unique path data in the shipped output and inspect the linked
   modules. Number 51 must always be absent. Make one import reach the
   entire catalogue and see the check fail. A size delta alone cannot
   prove elimination.

## Order

Each row is a piece of at most a day. Start the outside trial first and add the failing case to it with
each piece. A row that needs a coming Velt waits at its failing example.

| Order | Piece | Needed |
|---|---|---|
| 1 | Publish A and B locally, compile the three consumers and wrong-target cases | 0.7.0 |
| 2 | Publish C with two entries, shared props and a mark in a caption. Prove native isolation | 0.7.0 |
| 3 | Type the two SVG tags and check server markup, page creation and takeover | 0.7.0 |
| 4 | Read and validate the small path grammar, with winding and scale tests | 0.7.0 |
| 5 | Rasterise one mask, cache it in the atlas and test eviction | 0.7.0 |
| 6 | Draw the native tag with inherited colour and check the repeated marks | 0.7.0 |
| 7 | Prove release sizes and absence of unused marks. Publish the author contract | 0.7.0 |
| 8 | Prove archive contents, exact identities and clashes in the file plan | 0.7.0 |
| 9 | Bind the proposed file reader in development and in a moved desktop app | 0.7.0 |
| 10 | Serve indexed package files to a page and separate public URLs from server reads | 0.7.0 |
| 11 | Register fonts from bytes and prove two faces with the same family work | 0.7.0 |
| 12 | Bind the byte reader in each phone host as it arrives, one piece per host | Later |
| 13 | Consider automatic entry selection and module identity separately if the outside trial warrants them | Later |

Keep font subsetting and richer vector graphics for separate proposals when a real package needs them.
