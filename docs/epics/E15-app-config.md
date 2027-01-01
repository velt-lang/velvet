# E15 · What the system knows about an app

**Plan. Everything in these files may ship with the app. Keep passwords,
private keys and signing details out.** The signing step gets what it needs
from outside the project.

## One app, three icons on the same phone

Field Notes opens a notebook from a file or a link. It can take a picture
for a page. A developer can keep a test copy beside the store copy without
either opening the other's links. This is the whole proposed
`app.config.velt`, beside `package.velt`.

```ts
import type { AppConfig } from "velvet/app";

export const app: AppConfig = {
  title: "Field Notes",
  id: "org.example.notes",
  icon: "assets/icon.png",
  category: "utility",
  opens: ["notes"],
  scheme: "fieldnotes",
  permissions: {
    camera: "Take a picture to put on the open page.",
  },

  mac: { category: "productivity" },
  windows: { icon: "assets/tile.png" },
  linux: { opens: ["notes", "md"] },
  ios: { plist: { UISupportsDocumentBrowser: true } },
  android: { manifest: { application: { allowBackup: false } } },
  web: { display: "standalone" },

  variants: {
    store: {},
    staging: {
      idSuffix: ".staging",
      nameSuffix: " (Preview)",
      schemeSuffix: "-preview",
      iconBadge: "TEST",
    },
    dev: {
      extends: "staging",
      idSuffix: ".dev",
      nameSuffix: " (Dev)",
      schemeSuffix: "-dev",
      iconBadge: "DEV",
      web: { permissions: { camera: false } },
    },
  },
};
```

| Variant | Title | Installed id | A link to page 7 | Badge |
|---|---|---|---|---|
| `store` | Field Notes | `org.example.notes` | `fieldnotes://page/7` | none |
| `staging` | Field Notes (Preview) | `org.example.notes.staging` | `fieldnotes-preview://page/7` | TEST |
| `dev` | Field Notes (Dev) | `org.example.notes.dev` | `fieldnotes-dev://page/7` | DEV |

On the web the development copy also leaves out the optional camera.
On Linux each copy opens Markdown too. A system that cannot register a
file type or link reports that in the packing plan.

An app that only needs a title and an id can stop after those two fields.
The package already gives the program's name, version and description.
The running program can read the packed name, for example
`appVariant() == "staging"`. Choosing a server or a log level from that
name belongs to the program's own settings.

## Choosing a copy

`velvet/app` is a proposed small package in `packages/app`. Only the app
imports it. A library never imports it, even for types. The packer checks
a library's data against the same schema. The package exports the type
`AppConfig` and one query, `appVariant(): string`. The app can narrow that
string to its own choices. On a phone the launcher supplies no development
shell. The packer writes the selected name into the program as a constant.
It is available before a window exists. No file to find at run time.

Use `velt dev` to run the app and `velt build` to build it. Velvet adds
only two operations, provisionally called `config` (print the result)
and `pack` (make the archive). Choose a variant by name for any of them.
Print the choice and final id before doing anything.

| Without a choice | Copy |
|---|---|
| Local run or build | `dev` if declared, otherwise the base. Stop before installing if the id would replace the store copy. Require an explicit choice then. |
| Packing or inspecting a package | `store`, the base with any `store` changes. Pass that same choice to the build. |

This keeps a forgotten option from replacing somebody's installed app.
An unknown name lists the choices and stops. A debug build can use the store
identity. A release build can carry the test badge. Neither chooses a
signing key. Keep each result under `target/<system>/<variant>/` and
refuse to pack a binary made for another choice. Leave the existing
[E15](E15-packaging.md) command as a way to pack the default copy.

**Open with Velt.** How does someone with Velvet only as a package invoke
its two operations, and how does the selected name reach `velt dev` and
`velt build`? A build constant or a small generated module could carry it.
Either must be an input to the build, so changing only the variant changes
what the program reads. The command spelling is still open.

## What comes with a package

Suppose Field Notes uses a notebook package which can take pictures.
That package brings in the camera. Here is the camera's whole proposed
`needs.velt`, next to its own `package.velt`.

```ts
export const needs = {
  permissions: { camera: "optional" },
  android: { features: { "android.hardware.camera": { required: false } } },
};
```

The camera can be absent. The package must report that taking a picture
is unavailable. A scanner which cannot work without a camera would say
`"required"`. Neither supplies the words shown to the person.

A shortened printout for iOS with the staging variant
would read as follows. The full form gives the origin of every value,
including defaults, removals and any names it replaced.

```text
ios / staging
title     Field Notes (Preview)          app.title + staging.nameSuffix
id        org.example.notes.staging      app.id + staging.idSuffix
scheme    fieldnotes-preview             app.scheme + staging.schemeSuffix
icon      assets/icon.png + TEST         app.icon + staging.iconBadge
plist     UISupportsDocumentBrowser true app.ios.plist
camera    optional                       notes -> notebook -> camera/needs.velt
          NSCameraUsageDescription       app.permissions.camera
          Take a picture to put on the open page.
```

Take the sentence out and packing stops before compiling or signing.

```text
ios / staging   notes -> notebook -> camera/needs.velt:2
Missing app.config.velt permissions.camera.
Say why Field Notes needs the camera, or set camera to false to leave it out.
```

A sentence counts as the app's agreement to include a permission.
Whitespace does not count. An unanswered request blocks every build that
would ship it. The inspection command can still show the incomplete plan.
An explicit `false` removes the optional request and anything needed only
for it. Refusing a required one stops with the dependency path and the
choice to remove that dependency. A declared permission still needs the
user's consent when the system asks. Where the system chooses its own
prompt, use the app's sentence to explain the request beforehand.

## Resolve once, write from that result

1. Start with the packages the program uses for this target, including
   those reached through others. Ask Velt for the resolved list. Until it
   can give it, follow all declared dependencies transitively, list the
   extra candidates as such and warn that the list is conservative. Visit
   each resolved package once. Keep all paths that led to a request.
   A missing declared file gives its path and package. A library with no
   `needs.velt` asks for nothing.
2. Collect package requests by key before applying the app. Show even
   equal requests with both origins. One required request makes the
   permission required. Different values for the same key need an
   explicit app choice. If two requirements cannot both hold, stop.
   The order in which packages were found never decides.
3. Apply the common app fields, then the chosen system. Follow `extends`
   from the oldest parent to the chosen variant. At each level apply its
   common fields then its system fields. Reject loops and missing parents
   with the chain of names. A variant may change the id, title or icon
   outright. Apply each final suffix just once, after all overrides. So
   `.dev` replaces `.staging` and does not follow it. Check the final id
   and scheme for the target. Flag two copies that would share one.
4. Objects merge by field. **A list replaces the whole earlier list.**
   Linux needs both entries in `linux.opens`. Writing only `["md"]` would
   lose `notes`. An empty list clears it. Scalars replace. In maps of
   requests `false` removes a key. In a manifest field such as
   `allowBackup` it is an actual Boolean value. Use a separate `remove`
   list of field paths for native entries where false has that meaning.
5. Produce one plain result. Each writer gets only that result. Provide
   typed fields for Apple property lists and entitlements, Android
   application attributes, services and features, Windows manifest
   entries and web manifest fields. Accept nested data where the format
   allows it. Reject raw markup and duplicate ways of setting an id or
   adding a permission. Check the final native manifests too, so a
   dependency cannot add a permission behind the app's back.

### Reading without running a package

Keep the familiar typed export of `package.velt`. Allow a type import
and one literal tree of text, numbers, booleans, lists and records.
Reject calls, computed keys, spreads, value imports and duplicate keys
with file, line and field. A closed schema catches a misspelt field or a
stray `password`. No type can tell a secret hidden in a title.
Check file references inside their owning package before copying.

A tiny program importing a trusted example and printing it is a useful
first trial **after approval**. Compare its output with the data reader.
Running a dependency to discover its permissions would already give it
the rights of the build. Instead read the literal as data, then check it
as `AppConfig` or against the packer's `Needs` type. If reading the
literal needs a coming Velt, settle that first. No command in either file.

Regenerate the native folders each time and leave them out of source
control. Keep extra resources and templates in the project. Give the
project a separate, explicit preparation step for files of its own.
Always check what was packed against the resolved result. A future cache
must include the templates, resources, package data and variant too.

## How others do it

- [SignalX Lynx](https://github.com/signalxjs/lynx/blob/main/examples/showcase/signalx.config.ts)
  gives a variant its own identity and icon badge. We keep inheritance
  and suffixes. Its [camera](https://github.com/signalxjs/lynx/blob/main/packages/lynx-camera/signalx-module.json)
  brings usage text too. Only the app knows why someone would open its
  camera, so the app supplies that text here.
- [Expo](https://docs.expo.dev/workflow/configuration/) has common fields
  and system parts. Its [variants](https://docs.expo.dev/build-reference/variants/)
  can use a build variable. Its [permission guide](https://docs.expo.dev/guides/permissions/)
  explains what plugins add. Here the command names the variant and shows
  those additions before a build.
- [.NET MAUI](https://learn.microsoft.com/en-us/dotnet/maui/fundamentals/single-project)
  merges shared app identity with native manifests. [.NET configuration](https://learn.microsoft.com/en-us/dotnet/core/extensions/configuration)
  separately reads settings such as `appsettings.Production.json` when the
  program runs. Keep that boundary. One variant name crosses it.
- [Tauri](https://v2.tauri.app/develop/configuration-files/) overlays a
  system file and can take another with `--config`. We keep its rule for
  lists but put the changes together so a reader can compare them.
  Flutter uses [Android flavours](https://docs.flutter.dev/deployment/flavors)
  and [Apple schemes](https://docs.flutter.dev/deployment/flavors-ios).
  Its `appFlavor` is useful even without access to the build environment.
- [Capacitor](https://capacitorjs.com/docs/config) and
  [NativeScript](https://docs.nativescript.org/configuration/nativescript)
  have typed project files. [Dioxus](https://dioxuslabs.com/learn/0.7/guides/tools/configure/)
  groups settings in `Dioxus.toml`, including a web section.
  [Electron Forge](https://www.electronforge.io/config/configuration)
  also accepts a separate `forge.config.js`. A separate file lets the
  package manifest keep its current job. A literal keeps inspection safe.

## In what order

1. Read and print Field Notes for every target. Try a misspelt permission,
   two libraries in opposite orders, a missing file, a missing sentence,
   a removed optional feature and a cycle. Delete the Linux `notes` entry
   and check that it really disappears. A call in a package's data must
   fail without running it.
2. On the three desktops replace `app.txt` for Hello and Hearth. Keep
   reading the old file during migration, refuse both files together.
   Compare the packaged titles, versions, icons and file types with E15.
   Use the existing icon when migrating, a default for a new app without
   one. Check the actual archive after changing only a template. Start two
   variants from another folder and read their names back.
3. With [E24](E24-phones.md) check the phone manifests, install two copies,
   follow a link to each and inspect the permission prompts. Check web
   output against its manifest and what the browser can register. In every
   case compare the shipped files with the printed result. A writer that
   drops the selected variant or brings back a removed permission fails.
