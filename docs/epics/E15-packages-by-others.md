# E15 · Packages that extend Velvet

**Can someone publish an icon package?** Yes. A window already lets a package paint its own element.
Make the icon our proof of that contract. Keep its path reader and drawing code in the outside package.
On the web the same shape goes into an inline SVG.

## Four packages an author can write

Use the [framework's imports](../framework/README.md#which-import-for-what). The manifests illustrate
the 0.7 line. Apps also name dependencies by version and set `jsx.importSource` for their target.

### A · On every target

A shared caption asks the caller for its mark during render. The core has no tags of its own.
A `<span>` or `<text>` in this package is a type error.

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

### B · On one target

Only a live page supplies `root`. For HTML also shown by a server, use `velvet/web` instead.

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
/** @jsxImportSource velvet/web/page */
// In the page's entry
import { component } from "velvet/web/page";
import { RootLabel } from "root-label";

export const Details = component<{}>(() => () => <RootLabel />);
```

The package can keep `velvet/web` as its JSX source because it only writes a `<span>`.
The app's entry uses `velvet/web/page` because it writes the page-only tag `<RootLabel />`.
Using that tag directly in shared HTML, on a server or in a window must fail at check time.
Likewise for a native component on the web. A slot can carry a value already widened to `Child`.
If misplaced, display stops before writing it and names the element and both targets.

**Require a fallback.** In A the page can pass `() => <RootLabel />`, the server `() => "Document"`
and a window `() => <text>Window</text>`. Opt out explicitly with `() => null`. For takeover, show
the same fallback on server and page until the page mounts.

### C · One contract, two implementations

Publish three packages. Installation checks native permissions across the dependency graph,
even for modules the app never imports. A web app takes only `icons` and `icons/web` for its marks.
A window takes `icons` and `icons/native`. Both use the same shapes and props.

```ts
// icons/package.velt
import type { Package } from "velt/package";
export const pkg: Package = { name: "icons", version: "1.0.0" };
```

```ts
// icons-web/package.velt
import type { Package } from "velt/package";
export const pkg: Package = {
  name: "icons/web", version: "1.0.0",
  jsx: { importSource: "velvet/web" },
  dependencies: { "icons": "^1.0.0", "velvet/web": "^0.7.0" },
};
```

```ts
// icons-native/package.velt
import type { Package } from "velt/package";
export const pkg: Package = {
  name: "icons/native", version: "1.0.0",
  allowNative: ["velvet/gpu", "velvet/platform", "velvet/text"],
  dependencies: { "icons": "^1.0.0", "velvet/native": "^0.7.0" },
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

```tsx
// icons-web/src/lib.velt
import { component } from "velvet/web";
import type { IconProps } from "icons";

export const Icon = component<IconProps>(({ props }) => () => (
  <svg width={props.size} height={props.size} viewBox="0 0 24 24" aria-hidden="true">
    <path d={props.shape.d} fill="currentColor" />
  </svg>
));
```

```ts
// icons-native/src/lib.velt
import { component, customElement, Tag, type Place, type Style } from "velvet/native";
import type { IconProps } from "icons";
import { Mark } from "./mark";

const tag = new Tag("icons-mark", (p: Place) => new Mark(p));
export const Icon = component<IconProps>(({ props }) => () => {
  const box: Style = { width: props.size, height: props.size };
  return customElement(tag, ["style", "d", "silent"], [box, props.shape.d, true], [], null);
});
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

The caption supplies the text. An icon-only button needs its own label. The decorative mark stays
silent. Keep each shape a separate import, with no table of names that would pull in the lot.

**Choose at the entry.** `icons/web` serves page and server, `icons/native` the window. The
`browser` condition separates a page's script from `default`, which covers both server and window.
An automatic choice at import needs a coming Velt with a target carried through dependencies,
understood by editor, checker, builder and packer. It must reject missing halves and compare props.
Explicit entries give the checker the right type today.

**Pass the mark in.** Use a required typed prop for one mark, a `Define.Slot` for optional decoration
or repeated rows. A lookup by name would require registration per app and server request and a rule
for missing names. A small record of typed functions serves a family of controls without a registry.

### D · A capability

A camera package owns a header and a `declare c("capture")` binding. The app allows `camera`
in `allowNative` and calls it only on a press.

```ts
import { take } from "camera/native";
export async function photograph() {
  return await take();
}
```

```ts
// Within camera/package.velt, for a first implementation on Windows
native: {
  c: { capture: { headers: ["native/capture.h"], sources: ["native/win/capture.c"] } },
  targets: ["x86_64-pc-windows-msvc"],
}
```

```ts
// Proposed camera/src/app.needs.velt
export const needs = { permissions: { camera: "optional" } };
```

The app supplies the permission sentence in `app.config.velt` or disables the optional camera.
Later, the same C interface calls Java through JNI on Android and Objective-C on iOS. Ask for access on use. Report denial,
cancellation and absent hardware separately. Never open a camera at import.

Check the selected entry and its declared targets before linking. For example, report
`camera/native has no implementation for Linux (required by notes → scanner → camera)`.
A page importing a missing `camera/web` fails at the import. Checking native coverage against
the selected build during type checking may need a coming Velt. An app supporting that target
can supply a file picker instead and omit the camera dependency there.

## What an outside package can draw today

Use the [custom element contract](../contracts/README.md#elements-of-other-packages).
[`velvet/native`](../../packages/native/src/lib.velt) exports `Tag`, `Custom`, `customElement`
and `Painting`. Wrap a package-qualified tag in a typed component as in C. No change to the app's
JSX runtime. An author wanting literal tags can supply a runtime with `jsxWithTags` and its own
`IntrinsicElements`. A file has one runtime.

| What the package owns | Where the window draws the line |
|---|---|
| Drawing | [`Custom.paint`](../../packages/native/src/custom.velt) gets a scene, box in points, scale and corners. [The stage](../../packages/native/src/stage.velt) paints it between background and children with scrolling, clips and opacity in place. Draw boxes, text, glyphs and images, handle hits and expose accessible parts. |
| A surface inside its box | Render to a sampled target texture, then call [`Scene.layer`](../../packages/scene/src/scene.velt) with premultiplied alpha. [Canvas3D](../../packages/canvas3d/src/canvas.velt) updates that texture in `redraw()`. A [`Surface`](../../packages/gpu/src/surface.velt) needs a platform window handle. An element gets no child OS window or right to present the host's frame. |
| A shader | Use [`velvet/gpu`](../../packages/gpu/src/lib.velt) pipelines and passes on the UI thread to draw WGSL into that texture. The element cannot insert its own shader into the scene's batch. Recreate resources on device loss and release them in `end()`. |
| Native code | A component can call its package's own allowed C as in D. No automatic facility embeds an OS control in the scene. |

### Build the icon outside Velvet

There is no general SVG path painter. The package can already rasterise a path into an RGBA
[`Image`](../../packages/scene/src/image.velt). `Scene.image` uses its alpha when tinted.
The package supplies `imageFor`, its rasteriser and cache.

```ts
// icons-native/src/mark.velt
import { Custom, elements, type Painting, type Place } from "velvet/native";
import { imageFor } from "./raster";

export class Mark extends Custom {
  d: string = "";
  constructor(place: Place) { super(place); }
  override set(name: string, value: any): bool {
    if (name !== "d") return false;
    this.d = value as string;
    return true;
  }
  override paint(on: Painting): void {
    const ink = elements.color(this.place.id);
    const image = imageFor(this.d, on.width * on.scale);
    on.scene.image(image, on.x, on.y, on.width, on.height, { tint: ink });
  }
}
```

**One small addition.** [The inherited colour](../../packages/native/src/element.velt) is reachable
through the element table today. Expose that lookup as `Custom.textColor()` so authors need no
element IDs and only callers pay. Test repaint on an ancestor colour change. Keep the table private
to the implementation thereafter. No built-in icon tag.

Normalise a filled path to 24 units at publication. Accept absolute `M L Q C Z`, multiple contours
and non-zero winding for holes. Reject unbounded or invalid input with its offset. Leave strokes
to the author to expand. No XML, CSS, filters or animation. Parse once and rasterise antialiased
coverage at each requested physical size. Cache by geometry and pixel size, independent of tint.
Images up to 256 pixels per side share the scene's image atlas today. Larger ones can have their
own texture. Bound the cache, dispose unused images once no element holds them and replace lost ones.

## Package files

A package brings files as an app does: what lies in its folder `src/assets/` is there by name, on every system and wherever the package came from.

```ts
import { packageAssets } from "velvet/files";
export async function tap(): Promise<u8[]> {
  return await packageAssets("chimes").read("sounds/tap.wav");
}
```

It gives the same `Files` as [`assets()`](E15-packaging.md#how-it-finds-its-files). A name that no package of the app has, or one without files, is an error that
says so: a package that asks for its own files has them, or was packed wrongly.

- **In `src/assets/`**, as a published package carries `src/` and not what lies beside it. All visible files there go along, by the rules for an app's
  `assets/`: no list to keep in step. What shouldn't reach an app lies elsewhere.
- **The key is the package's name alone.** An app has one version of a package (the packer refuses a lock with two), so the author keeps none in step.
- **In a packed app beside `assets`, not in it:** `package-assets/<name>/`, with a `.` for each `/` of the name, as Velt's own cache has it. So an app's
  files and a package's can't meet, `assets().list()` shows the app's own, and no name has to be kept free.
- **Only what the app itself depends on goes along**, directly or through another: not what its tests alone use. `--plan` names each package with its files' number
  and size.

| Where | How they are found |
|---|---|
| In development: `velt run`, `velt dev`, `velt test` | The folder of each package stands in the record that `velt install` leaves in the app's `target/velt`, for a registry's, a repository's and a folder's alike. It is read once, when a package first asks |
| Windows, Linux, a Mac, packed | `package-assets`, `../share/package-assets`, `../Resources/package-assets`, from the program on |
| A page | Beside the page, in the list `assets.json`, as the app's own; each is fetched when it is read |
| Android | In the `.apk`, in `package-assets/<name>/` at its root, as they are: each is read as a part of that one file. Written and tried with made-up files; no device has seen it |
| iOS | The bundle's resources: later |

**Not by the source file's own place** (`import.meta.dirname`), though Velt has it: a program that asks for it holds a folder of the machine that built it,
and the packer refuses such a program.

**What is made of them.** A picture by its name, `loadImage(name, { from })`, knows where it came from: after a lost graphics card it is read again by itself.
`addFontBytes(bytes, family)` beside `addFont(path)`: the bytes are copied and kept, and the family's name is the package's own, whatever the font calls itself.
A family may have several fonts, each at the weight and slope it says it has; other bytes at a place that is taken are refused.

### How others do it, for files

* Flutter: a package lists its files in its manifest, an app asks by
  [`packages/<name>/…`](https://docs.flutter.dev/ui/assets/assets-and-images#bundling-of-package-assets), and a file below the package's `lib/` can be named by the app
  without the package's help. Taken: the package's name as the key, and files that come along without the app's doing. Otherwise: no list in
  the manifest, and the package asks for its own; an app that wants one asks by the same call.
* .NET MAUI: [raw assets](https://learn.microsoft.com/en-us/dotnet/maui/fundamentals/single-project#raw-assets) are found by a pattern of folders, and one call opens
  one on every system. Taken: a folder whose files go along, and one call. Otherwise: they are one flat room for all there; here each package has its own.
* Swift packages: each gets [a bundle of its own](https://developer.apple.com/documentation/xcode/bundling-resources-with-a-swift-package), `Bundle.module`, so names can't
  meet. Taken: a room of its own. Otherwise: that accessor is generated for each package; here the package says its name.
* Android's libraries put theirs into [one folder with the app's](https://developer.android.com/studio/projects/android-library#Considerations), where a later one wins over
  another of the same name without a word. Not taken: two rooms can't collide.

## The promise to authors

Support documented components, props, slots, state and data in `velvet/core`, the target entries,
the custom element contract and documented drawing and file APIs for the compatible release line.
Reserve `velvet/core/target` for implementers working in step with the core. Internal tables,
`core/stays`, the HTML writer, generated runtimes and private imports may change.

Name each direct dependency with the lowest compatible version. Test at that floor and the latest
compatible release. Here `^0.7.0` means the 0.7 line. Require one compatible core per app and report
both dependency paths when ranges cannot meet.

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

## Proof from outside

Publish A, B and C to a local registry with Velvet. Start in an empty folder with a fresh cache,
versioned dependencies and one app with three entries. No workspace paths. Use our own shapes.
For the first proof use precomputed coverage at one size in `imageFor`. Repeat with the path reader.

1. Check all entries and reject core tags, a missing mark, wrong props and each misplaced component.
   Pass a foreign `Child` through a slot and check the diagnostic and empty output.
2. Install the web app without native permissions. Check its lock excludes the window packages.
   Break the native package's trial C dependency. The window must fail while page and server still
   build without a window SDK. Inspect compile and link records.
   When D follows, also check an unsupported target and an app missing its permission sentence.
3. Compare window contours, colour and label with escaped server SVG, browser creation and takeover.
   Check node identity, namespace and live updates. At two scales count uploads and draws for thousands
   of repeated marks. Recolour without another upload, force eviction and simulate device loss.
4. Publish 51 shapes. Compare identical release builds with zero, one and fifty imports. Report
   executable, HTML, raw and compressed script and asset bytes separately. Check linked modules
   and unique shape data. Mark 51 must never ship. Import the whole catalogue and see the check fail.
5. After packing, move the app and disconnect the registry. Read the same files as in development,
   including a transitive file and a page under a URL prefix. Test a file change, a duplicate version,
   name clashes, two fonts of the same family and a phone reader without a path.

### What the proof found

Rows 1 to 4, 6 and 7 stand as programs under `scripts/outside`, run by `scripts/outside-test.sh --packages`; the guide made of them is
[docs/extending.md](../extending.md). `machine`, `machine/web` and `machine/native` are D without a permission: C of a package's own beside a page's half
that has none. Where the plan above and what is there differ:

- **A missing system is told late.** The plan wants "no implementation for Linux" with the way to the package, before linking. The install and
  `velt check --target` are silent and the build ends with the linker's undefined reference. A browser is told at check time, by the C function's name.
  The words need a coming Velt.
- **`targets` is no list of what it runs on.** A system that it leaves out gets the C built from the published sources when the app is: that is the rule, and
  only a missing file is a refusal.
- **C needs one source for all systems.** A library with files for each system alone is refused in the manifest, so the shared file is there always.
- **Page or server, in one package.** The condition `browser` works for the page's script and is called "never chosen" by Velt, as no package it knows
  brings it. So `icons/web` and the like shouldn't need two files: better ask once the component is shown, which a server's never is.
- **The size of a set.** One mark of 200 letters is some 250 bytes in a page's script, fifty are 12.6 KB (5.6 KB packed). None that the app doesn't
  name is in the script or in a server's program (`scripts/outside/many.mjs`). Not measured in a window.

Row 5 (`Custom.textColor()`) isn't built: the outside icons take the colour by `elements.color`, as written above. Of the proof's point 3 the
thousands of marks, the eviction and the lost device are open.

## Order

Each row is at most a day. Start with a failing case and keep the proof outside the checkout.

| Order | Piece | Needed |
|---|---|---|
| 1 | Publish A and B locally and check the consumers and refusals | 0.7.0 |
| 2 | Publish C as three packages. Prove native isolation and show a fixed-size mark | 0.7.0 |
| 3 | Check SVG server markup, page creation and takeover | 0.7.0 |
| 4 | Measure the one and fifty icon builds and prove unused shapes absent | 0.7.0 |
| 5 | Expose inherited colour on `Custom` and test repaint | 0.7.0 |
| 6 | Read bounded paths in the outside package and test winding | 0.7.0 |
| 7 | Rasterise and cache there. Repeat the size and drawing proof | 0.7.0 |
| 8 | `packageAssets` in development and beside a program, from each kind of source | 0.7.0 |
| 9 | The packer takes them along on Linux, Windows and a Mac; its plan names them; a moved app reads them | 0.7.0 |
| 10 | A page's list has them; a picture by its name comes back after a lost graphics card | 0.7.0 |
| 11 | Register fonts from bytes and test distinct faces | 0.7.0, after the packer |
| 12 | Prove D on desktop with the settings file and permission checks: `scripts/outside/asks.sh`. Seen on Linux and on a Mac; Windows is to come | 0.7.0, after the packer |
| 13 | Bind resource reads, then camera access, one piece per phone host for each | Later |

## Later: phones

A plan, agreed and not built, but for the first row of its order. A package's own half on an iPhone, an iPad or Android needs a coming
Velt. Two things are then the package's, and one of them the packer's to bring:

| Half | How it comes into the app |
|---|---|
| C, and Objective-C for iPhone and iPad | `platforms: { ios: …, android: … }` in `package.velt`, as on a desktop. It is built into the app's one program or library, and the packer has nothing to do. An iPhone's half may be built beforehand, on a Mac, or go along as its sources, which are then built where the app is: a Mac with Xcode either way |
| Java for Android | `android: { java: "native/android/java" }` in `app.needs.velt`. **The packer makes it from the source** |

**Most packages need no Java.** Android has C for the [camera, sound, sensors and decoding](https://developer.android.com/ndk/guides/stable_apis).
Java is for what has none: asking a person, choosing a photo, sharing, a tap that is felt, notices.

- **From source, by `javac` and `d8`,** into a second file of classes beside the host's. Android
  [reads several by itself](https://developer.android.com/build/multidex) since version 5. The JDK, the platform and the build tools that
  packing asks for today have both programs. An app without such a package starts neither, as the host's classes come finished.
  A finished file from each author would be nothing that anybody can read, and would have to fit their tools and ours.
- **Refused, with the package and the path:** a class outside a Java package that begins with the package's own name (`acme/camera`:
  `acme.camera`), a class that is there twice, and whatever `javac` says.
- **No `.jar`, no `.aar`, no Maven, AndroidX or Kotlin for now.** That shuts out what Google gives only as a library: paying, signing in,
  its maps, its push messages. The guide will say so.
- **From C to Java.** `velvet/platform` hands over a table of functions by one call: this thread's `JNIEnv`, the app's `Context`, a class
  by its name. A C file includes nothing of another package, so the author lays a copy of the table's header into their own `native/`. The class has to
  come from the host: [`FindClass`](https://developer.android.com/ndk/guides/jni-tips) knows an app's classes only as the library is loaded or
  below a call from Java.
- **What the activity is answered** (may I, which photo) goes to the package by one public class of the host, which keeps the question while
  the phone turns. Asking the person, in [E15-app-config](E15-app-config.md#choosing-a-copy), stands on it.
- **Objective-C has one room for all classes:** each name begins with the package's. What the half wants to hear of the app's life it takes from
  `NSNotificationCenter`.
- **Not planned:** a service, a receiver, a provider or an activity of a package's own, code that runs while the app doesn't, a view of the
  system's inside ours. Sharing a file will be the first to miss its provider.

**How others do it.** [Flutter](https://docs.flutter.dev/packages-and-plugins/developing-packages) and
[Expo](https://docs.expo.dev/modules/module-config/) have a package name its classes for each system in a file, and the app says nothing. **Taken.**
Both build through Gradle and CocoaPods. **Not taken.** In [Tauri](https://v2.tauri.app/develop/plugins/develop-mobile/) the class that a plugin begins
from asks for permissions. **Taken**, as the host's. Its halves send messages to each other. **Not taken:** C is there, and is quick enough for a
camera's pictures. [React Native](https://reactnative.dev/docs/turbo-native-modules-introduction) makes the halves from a typed description.
**Not taken:** `declare c` against the header is one.

| Order | Piece |
|---|---|
| 1 | What the app said yes to reaches `appAllows` on a phone: the header, the packer's files and the page are there; the two hosts' own lines come with them |
| 2 | The needs' field, `javac` and `d8`, the second file of classes, the refusals |
| 3 | The activity's answers, then the table for C |
| 4 | With that Velt: our own manifests name both systems, and `microphones` of `scripts/outside` gets its two halves |
| 5 | The guide's part |
