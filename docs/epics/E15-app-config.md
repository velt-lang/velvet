# E15 · What the system knows about an app

**Plan. Everything in these files may ship with the app. Keep passwords,
private keys and signing details out.** The signing step gets what it needs
from outside the project.

The name is `app.config.velt`, next to `package.velt`, much like
[Expo's app config](https://docs.expo.dev/workflow/configuration/).
**Keep the single file.** The four apps below fit it. A site still has
to vouch for a link, and a publisher still has to vouch for the build.
Each example is a complete proposed file. The examples describe the
finished design. The table below says what comes first.

[Field Notes](#field-notes) · [Desktop tool](#swatches) ·
[Game](#windward) · [Web app](#tide-table) ·
[Decisions](#what-each-writer-needs) · [Compatibility](#reading-a-file-from-another-version) ·
[Field check](#field-check-against-five-references)

## Field Notes

**One app, three icons on the same phone.** Field Notes opens a notebook
from a file or a link. It can take a picture
for a page and share the page as a file. A developer can keep a test copy
beside the store copy without either opening the other's links.

```ts
import type { AppConfig } from "velvet/app";

export const app: AppConfig = {
  title: "Field Notes",
  id: "org.example.notes",
  build: 42,
  icon: "assets/icon.png",
  category: "utility",
  opens: ["notes"],
  scheme: "fieldnotes",
  language: "en",
  permissions: {
    camera: "Take a picture to put on the open page.",
  },
  locales: {
    sv: {
      title: "Fältanteckningar",
      permissions: { camera: "Ta en bild till den öppna sidan." },
    },
  },
  share: { send: ["application/pdf"] },

  mac: { category: "productivity" },
  windows: { icon: "assets/tile.png" },
  linux: { opens: ["notes", "md"] },
  ios: {
    minimum: "17.4",
    plist: { UISupportsDocumentBrowser: true },
    icons: { dark: "assets/dark.png", tinted: "assets/tinted.png" },
    privacy: { collected: [], tracking: false },
  },
  android: {
    minimum: 29,
    manifest: { application: { allowBackup: false } },
    icons: {
      foreground: "assets/pen.png",
      background: "#143526",
      monochrome: "assets/pen-mask.png",
    },
  },
  web: { display: "standalone" },

  variants: {
    store: { links: [{ host: "notes.example.org", paths: ["/page/*"] }] },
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

In Swedish the test copy reads “Fältanteckningar (Dev)”. Only the store
copy claims the site's links. On the web the development copy leaves out
the optional camera in **both** languages. Linux opens Markdown too.
Each system can offer the exported PDF. If no share sheet is available,
the app offers Save a copy. Accepting a share from another app is a
separate job. No share extension is needed to send this page.

## Swatches

A desktop tool that opens a picture to pick colours from it.

```ts
import type { AppConfig } from "velvet/app";

export const app: AppConfig = {
  title: "Swatches",
  id: "org.example.swatches",
  icon: "assets/swatches.png",
  category: "utility",
  opens: ["png"],
};
```

The package provides its version. Opening a file the user chooses
needs no blanket request for access to the disk.

## Windward

A sailing game that prefers a wide screen.

```ts
import type { AppConfig } from "velvet/app";

export const app: AppConfig = {
  title: "Windward",
  id: "org.example.windward",
  build: 108,
  category: "game",
  icon: "assets/wind.png",
  orientation: "landscape",
  gamepad: "optional",
  launch: {
    image: "assets/sail.png",
    background: "#F2EBD4",
    darkBackground: "#102334",
  },
  android: { minimum: 30 },
  ios: { minimum: "17.4" },
};
```

The game accepts touch too. A controller connected after launch still
works. Landscape asks for both ways round and the game can resize.
The [large-screen rule on Android](https://developer.android.com/about/versions/16/behavior-changes-16)
has an exception for games identified as such. A category therefore
matters beyond the store listing.

## Tide Table

A web app the reader can install.

```ts
import type { AppConfig } from "velvet/app";

export const app: AppConfig = {
  title: "Tide Table",
  id: "org.example.tides",
  language: "en",
  icon: "assets/tide.png",
  web: {
    id: "/tides/",
    shortName: "Tides",
    startUrl: "/tides/today",
    scope: "/tides/",
    display: "standalone",
    themeColor: "#163955",
    backgroundColor: "#F1FAFF",
    icons: [
      { src: "assets/tide-192.png", size: 192, purpose: "any" },
      { src: "assets/tide-512.png", size: 512, purpose: "any" },
      { src: "assets/tide-mask.png", size: 512, purpose: "maskable" },
    ],
  },
};
```

The writer links the manifest from the page. It uses the title for
`name`, keeps the web id stable across changes to the first page and
checks the scope and actual PNG sizes. Serve that folder over HTTPS.
[Installation](https://developer.mozilla.org/en-US/docs/Web/Progressive_web_apps/Guides/Making_PWAs_installable)
depends on the browser. The app must arrange any offline behaviour.

An app that only needs a title and an id can stop after those two fields.
The package already gives the program's name, version and description.
The running program can read the packed name, for example
`appVariant() == "staging"`. Choosing a server or a log level from that
name belongs to the program's own settings.

## What each writer needs

**First** means in the first writer for the system concerned. The
desktops come first. **Later** reserves the spelling. Until the writer
supports it, an explicit request names the field and blocks that target.
Other targets can still pack. **Outside** means that the file will never
hold that value. These are proposed Velvet defaults. The links describe
the systems' rules.

| Field and scope | When and why | If absent |
|---|---|---|
| `title`, `id`, `category`, `opens`, `scheme` | First. The installed name and stable identity are required. The rest tell the desktop or phone what to offer. A system part may replace the defaults. | Refuse a missing title or id. Default to utility. Where a system's own list has no word for a category, as the Mac's has none for books, food, magazines, navigation and shopping, write none there and say so in the plan, never the nearest word. Register no files or schemes. Flag an unsupported association in the plan. An ending no table knows, such as `notes`, is the app's own kind of file: the plan says that no system is told of it yet, and nothing is registered until `associations` gives it a name and an owner. |
| `language`, `locales.<tag>.title` and `.permissions.<name>` | First. The prompt can appear before the app shows a page. Use language tags, [Apple's localised properties](https://developer.apple.com/library/archive/qa/qa1544/_index.html) and [Android resources](https://developer.android.com/training/basics/supporting-devices/languages). | With translations require a default language. Fall back per field from a regional tag to its language to the base text. A translation alone cannot fill a missing base reason. With no translations use the base text. |
| `build`, optionally replaced by `android.build` or `ios.build` | First on phones. A positive integer becomes [versionCode](https://developer.android.com/studio/publish/versioning) and the decimal [CFBundleVersion](https://developer.apple.com/documentation/bundleresources/information-property-list/cfbundleversion). The publisher or its release job advances it per installed id. Keep the display version from the package. | Require it for a phone store build. Use 1 for a local try. Packing twice never increments it. Validate the target's range and report the number. Only the publisher knows the last upload. |
| `links[].host`, `.paths` | First with verified links. Generate the matching site entries and app declarations together. Test copies need their own hosts or disjoint paths. | No claim on HTTPS links. An ordinary scheme still works where supported. |
| `orientation`, `gamepad` | First on phones. A preference for portrait or landscape must still allow for resizing. Advertise [controller support](https://developer.android.com/games/sdk/game-controller/visibility) only when selected. Distinguish optional from required hardware. | Follow the system. No controller requirement or store claim. The game handles input in code. |
| `ios.privacy`, `mac.privacy` in the app and each package | First for Apple delivery. A permission prompt and a [privacy manifest](https://developer.apple.com/documentation/bundleresources/privacy-manifest-files) answer different questions. | Missing means undeclared. Do not infer “collects nothing”. Refuse known uses missing a required reason. Require review of the app's own collection declaration for store delivery: an iPhone's plan for the store stops while the file says nothing of `collected` or of `tracking`, and a copy for one's own device does not. |
| `mac.minimum`, `windows.minimum`, `linux.minimum`, `ios.minimum`, `android.minimum` | First. Apple OS versions and Windows versions are text, Android uses an API number, Linux a glibc version. Keep the SDK used to compile outside the file. | Start with the target's supported floor, raised by dependencies. Print each cause. Refuse an explicit lower request or a binary needing more than advertised. |
| `launch.image`, `.background`, `.darkBackground` | First for the initial native frame. Use a centred mark and solid colours within the [Android splash](https://developer.android.com/develop/ui/views/launch/splash-screen) and [Apple launch](https://developer.apple.com/documentation/bundleresources/information-property-list/uilaunchscreen) rules. | Use the system launch screen and ordinary icon. If only a light colour is supplied, use it for both. Animation belongs to the running app. |
| `icon`, `android.icons.{foreground,background,monochrome}`, `ios.icons.{dark,tinted}` | First. Keep the plain PNG. Android takes [separate layers](https://developer.android.com/guide/practices/ui_guidelines/icon_design_adaptive) and an optional mask. Apple takes [appearances](https://developer.apple.com/documentation/xcode/configuring-your-app-icon). What is clear in the dark one stays clear, as the system puts its own dark ground there; the packer makes the tinted one grey. Each is a square of at least 1024 pixels. Badge each applicable variant. | From one image make the ordinary sizes. Leave extra appearances to the system. Reject half an adaptive pair. Without any icon use the default for a try and require artwork for a store submission. |
| `share.send` and `web.{id,shortName,scope,startUrl,display,themeColor,backgroundColor,icons}` | First with the corresponding share and web writers. Declare exported types and the installed page. | No declared share formats. An ordinary page without install metadata remains a page. |
| `permissions.<name>` on a Mac | Written, by text alone: **no Mac has signed one yet**. The app's sentence goes into `Info.plist` under the Mac's own key (the place is [`NSLocationUsageDescription`](https://developer.apple.com/documentation/bundleresources/information-property-list/nslocationusagedescription) there, the calendar has a second name for a macOS before 14). Under the [hardened runtime](https://developer.apple.com/documentation/security/hardened-runtime), which Apple's notarization wants, the camera, the microphone, the place, the contacts, the calendar and the photos each need a right as well: the packer signs with those. | No sentence and no right, and no file of rights where there is none. A sentence in `mac.plist` is refused: it would come without its right. |
| `rights.push`, `rights.groups`, `ios.entitlements`, `mac.entitlements` | Later with the owning feature. Check [push](https://developer.apple.com/documentation/usernotifications/registering-your-app-with-apns) and [shared groups](https://developer.apple.com/documentation/xcode/configuring-app-groups) against the signed app and profile. A declaration cannot grant a right. | No such rights. If requested without a matching account capability, stop before delivery. Ask for user consent separately. |
| `parts.<name>.{kind,idSuffix,entry,rights}` | Later. A widget, share extension or watch app has a separate entry, identity, manifest and signing checks. Derive its id from the **resolved** parent id and its suffix. Reject duplicate ids. | One app. Share out without another target. Never inherit all the parent's permissions into a part. |
| Signing credentials, account enrolment, server addresses, log levels and store uploads | Outside. Keep secrets out of the product and keep run-time choices independent of packaging. | No credentials invented for distribution and no upload. |

### Two checks a single manifest cannot settle

**Who owns the link?** For `https://notes.example.org/page/7`, include
the host in the app's associated domains or verified intent filters.
Give the site owner the matching entries under `/.well-known/`.
[Apple](https://developer.apple.com/documentation/xcode/supporting-associated-domains)
uses `apple-app-site-association` with the app id prefix and bundle id.
[Android](https://developer.android.com/training/app-links/configure-assetlinks)
uses `assetlinks.json` with the package id and SHA-256 fingerprint of the
certificate that signs the installed app. A store can sign again.
Use the distribution fingerprint in that case. Show missing evidence
in the plan. Never publish over another app's entries. Until the site
serves them and verification succeeds, expect the link to open in a
browser. A private scheme cannot prove site ownership.

**Two lists of links.** The file tells the system which schemes and
hosts lead to the app. The window's router takes a link only from the
list its `RouterProvider` is given: exact schemes and origins. The two
are written in different places and must say the same. The packer and
`velt dev` say so when a link that the system would hand over is one the
router would refuse, or the other way round.

The app writes the router's list once, as a constant, and gives it to
the provider. `unlikeLinks(plan, list)` of `velvet/app/links` compares
it with the copy's plan: the copy's own scheme and each host it claims,
in the router's words. `unreached(plan, pathsOf(pages))` names each page
that no link of a claimed host opens, because the file claims only some
paths there. The other way round is no fault: under its own links the
router takes every path and shows what is missing. Until the packer
has the app's table, an app's own test calls the two.

**Who uses the data?** Each `app.needs.velt` lists its own
`privacy.accessed` by API category and [approved reason codes](https://developer.apple.com/documentation/bundleresources/describing-use-of-required-reason-api)
inside the relevant Apple part. Include any collection by that package.
The app declares its own accesses, `collected` entries (type, purposes,
linked to a person, used for tracking), `tracking` and `trackingDomains`.
Keep the origins in the report and preserve required SDK manifests
in their bundles. Write the app's `PrivacyInfo.xcprivacy` from its
declarations and code shipped as part of the app. A library's reasons
cannot excuse the app's own use. An app setting cannot erase a library's
disclosure. If code still ships, removing its declaration is an error.

Apple asks for these reasons on iOS, iPadOS, tvOS, visionOS and watchOS,
and [not on the Mac](https://developer.apple.com/documentation/bundleresources/describing-use-of-required-reason-api).
Velvet itself reads the times of files and the time since the system
began in every app. An iPhone's plan therefore always holds those two
reasons with the origin "what Velvet itself needs". A Mac's holds none.

**The network on Android.** Android asks nobody before an app opens a
connection, but none opens unless the manifest says so. It is therefore
a flag without a sentence. A library that talks to the network says
`android: { network: true }` in its `app.needs.velt`. An app that does so
itself says the same in its file's Android part. The copy that
`velt dev` runs always has it. Hello says nothing and gets none.

## Choosing a copy

`velvet/app` is a proposed small package in `packages/app`. Only the app
imports it. A library never imports it, even for types. The packer checks
a library's data against the same schema. The package exports the type
`AppConfig` and one query, `appVariant(): string`. The app can narrow that
string to its own choices. **The name is no constant in the program: one
program serves every variant.** The packer writes the chosen name beside
it, as a small file in the packed app, and `appVariant()` reads that once,
before a window exists. On Android a packed file is none on disk, so our
Java host hands the name over at the start. The platform passes it on
with `packedBy` of `velvet/app/packed` as it is loaded. `appVariant()`
asks that first and looks elsewhere only when no name was packed. A packed
name that is none is an error and never a reason to look elsewhere. Under
`velt dev` and `velt run` it is an environment variable, and `dev` without
one. What was tried in staging is then the very program that goes to the
store.

The same small file has a second line, `allows: camera microphone`: what
the app said yes to. `appAllows("camera")` reads it, so that a package
which wishes for the camera shows no button where the app left it out. A
package has it from `velvet/platform`, as a library never imports
`velvet/app`. A file without the line says no to all, and where nobody
packed the app it says yes. (So does one that `scripts/package` packed
from an `app.txt`: it has no such file.) A phone and a page have it where they have the
name: `velvet.allows` in Android's manifest and in the page's head,
`VelvetAllows` in an iPhone's `Info.plist`. The host tells it with
`vui_host_allows`. It is a hint for what to show and protects nothing.

A phone and a page always have such a view, so one that says nothing means
no, whatever the copy is called. What starts an app for who works on it says
`*` in place of a list, which is all. The page of `velt dev` has that in its
head until it is packed; no packer writes it. On a computer all is allowed
where no file lies beside the program.

One rule reads the list everywhere: the names of `permissions`, as they are
written there, with one blank between each two. One name that is none makes
all of it nothing.

**Not built: asking the person.** When the first package of ours needs it,
one function in `velvet/platform`:

```ts
const camera = permission("camera");
camera.state;        // "granted" | "denied" | "ask" | "off"
await camera.ask();  // the state after it; shows something only when the state was "ask"
```

"off" is one word for two things, as a package does the same in both: the
app left it out, or there is no such thing here. The plan says which of
the two it was, to whoever builds. A system that has no such question
says "granted". Where only the use itself tells, as on Windows, the state
is "ask" and the use decides. Velvet never asks by itself. The states are
those of the web's
[Permissions API](https://developer.mozilla.org/en-US/docs/Web/API/Permissions_API)
and the two functions those of .NET MAUI's
[permissions](https://learn.microsoft.com/en-us/dotnet/maui/platform-integration/appmodel/permissions),
without its six states.

Use `velt dev` to run the app and `velt build` to build it. The proposed
package command `velt pack` makes the archive. `velt pack --plan` prints
the result without writing anything. Choose a variant by name.
Print the choice and final id before doing anything.

| Without a choice | Copy |
|---|---|
| Local run or build | `dev` if declared, otherwise the base. Stop before installing if the id would replace the store copy. Require an explicit choice then. |
| Packing or inspecting a package | `store`, the base with any `store` changes. Pass that same choice to the build. |

**Every copy but `dev` is held to what a store asks**: a build's number on
a phone, Apple's words on data. A store can't be told from a name, and a
copy called `release` is uploaded as easily as the one called `store`. A
variant that never goes to a store says so itself:

```ts
variants: { staging: { store: false, idSuffix: ".staging" } },
```

The plan then says `not for a store` in one line. The word is the
variant's own: one that extends `staging` says it again or is held. The
copy called `store` can't say it, and nothing of it is written into a file
of the packed app.

This keeps a forgotten option from replacing somebody's installed app.
An unknown name lists the choices and stops. A debug build can use the store
identity. A release build can carry the test badge. Neither chooses a
signing key. Keep each result under `target/<system>/<variant>/` and
refuse to pack a binary made for another choice. Leave the existing
[E15](E15-packaging.md) command as a way to pack the default copy.

**Settled with Velt.** The selected name is no input to the build. It
reaches a packed app as that small file, and a run under `velt dev` or
`velt run` through the environment. Changing only the variant changes
what the program reads and leaves the program as it is.

## What comes with a package

Suppose Field Notes uses a notebook package which can take pictures.
That package brings in the camera. Here is the camera's whole proposed
`src/app.needs.velt`. It lies in `src/`, and not beside `package.velt`,
because a published package takes along only `src/`, its licences and its
C sources. One found beside `package.velt` stops the plan and is told
where it belongs.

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
camera    optional                       notes -> notebook -> camera/src/app.needs.velt
          NSCameraUsageDescription       app.permissions.camera
          Take a picture to put on the open page.
```

Take the sentence out and packing stops before compiling or signing.

```text
ios / staging   notes -> notebook -> camera/src/app.needs.velt:2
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

1. Start with Velt's resolved list for this target, including packages
   reached through others. If it contains more than the program uses,
   show the extra candidates and warn that the list is conservative. Visit
   each resolved package once. Keep all paths that led to a request.
   A missing declared file gives its path and package. A library with no
   `app.needs.velt` asks for nothing; one from a registry without the file
   is named once in the plan as asking for nothing. Until Velt hands over its list, the
   plan reads `velt.lock.json` and each `app.needs.velt` itself, as data and
   only inside the project. A package that lies elsewhere or comes from
   a registry is named and stops the plan until its file is given by hand.
2. Collect package requests by key before applying the app. Show even
   equal requests with both origins. One required request makes the
   permission required. Different values for the same key need an
   explicit app choice. If two requirements cannot both hold, stop.
   The order in which packages were found never decides. Android
   features are collected the same way. An optional feature leaves with
   the permissions the app removed when every package naming it asked
   for nothing else. A required feature stays.
3. Apply the common app fields, then the chosen system. Follow `extends`
   from the oldest parent to the chosen variant. At each level apply its
   common fields then its system fields. Reject loops and missing parents
   with the chain of names. A variant may change the id, title or icon
   outright. Apply each final suffix just once, after all overrides. So
   `.dev` replaces `.staging` and does not follow it. Apply the name suffix
   to every translated title too. Resolve translations only for permissions
   that remain enabled. Check the final id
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

## Reading a file from another version

Use the resolved package version to choose the reader. **No file version
in the first format.** The checker and packer must agree on the schema
from that package. Check every variant and every system part, even on a
desktop that cannot build them. Otherwise a typo in a phone permission
may survive until release day.

- An old reader stops at an unknown field, including one in a dependency.
  For example, `app.config.velt:18 android.icons.monochrome is unknown.
  Check the spelling or update velvet/app and the packer together.`
  Never silently discard a new right or accept arbitrary top-level data.
  Keys under an explicitly open native dictionary are data. Validate the
  value type and reserve keys that have a shared spelling.
- Add optional fields with defaults that preserve existing output. For a
  rename, accept the old spelling for a full compatibility period, warn
  with the replacement and reject both together. For example, if
  `opens` ever becomes `fileTypes`, translate it **before** merging.
  Show a migration, never rewrite the source while packing.
- Never silently reinterpret existing input. If two meanings would both
  parse, introduce a required format discriminator for the new meaning
  before shipping it. Its absence keeps the original rules. Older readers
  then reject the new field. Run each published example against the next
  reader and compare the resolved plans.

## Field check against five references

This is a check of the configuration surfaces linked in the first
column. Each row covers a field or a family with the same decision,
including nested options. It does not try to enumerate arbitrary plug-in
keys, every build property in a general build system or every entry an
OS accepts. MAUI and Flutter spread settings over several files. Their
project and platform settings count even when absent from the shared
file. **Ours** includes a deliberate home elsewhere in Velvet. **Outside**
means we would leave the setting to the named owner. **Gap** means a real
choice still lacks a typed home. A native dictionary alone does not close
a gap.

| Reference and field family | Ours | Outside on purpose | Gap |
|---|---|---|---|
| [Expo app config](https://docs.expo.dev/versions/latest/config/app/) · name, description, version, locales, platforms, orientation, scheme | Title, package metadata, translations, orientation and scheme | Choose the target at pack time | Limit a product explicitly to a set of systems |
| Expo · slug, owner, current and original full names, repository URL, SDK, runtime version and policy, per-system versions | Package version and resolved dependencies | Hosted project identity, publication history and update compatibility | Per-store display versions |
| Expo · icon, theme, primary and background colours, Android status bar | Icon and launch colours | Status bar style, translucency and visibility follow the page | System appearance preference before the first page |
| Expo · development client, extra, plugins, cache provider, experiments and internal fields | Dependency requests in `app.needs.velt` | Development launch, run-time values, plug-in execution, caching, compiler, bundler, routes, module resolution, watch folders and internal history | — |
| Expo · updates, including policy, timeouts, embedded assets, endpoint, signatures, headers, patches, backup and retention | — | A separate update service would own the whole group | — |
| Expo iOS · bundle id, build number, deployment target, scheme, background, icon variants, plist, entitlements, privacy and associated domains | `id`, `build`, minimum, scheme, launch, icons, native fields, privacy and links | Team, bitcode, paths to published outputs, provider files and map keys | Store URL and export compliance declaration |
| Expo iOS · tablet support, tablet only, full screen, appearance, iCloud, Apple sign-in, broadcast push and contacts notes | Requests for rights and profiles, including push, come later | Account enrolment | Device families, scene restrictions and dedicated service declarations |
| Expo Android · package, version code, scheme, icons, permissions and blocked permissions, backup | Identity, build, icons, reasons, explicit removal and `manifest.application` | Published output paths, provider files and map keys | Play link |
| Expo Android · intent filter actions, data, categories and verification, keyboard layout, back gesture | Verified links and ordinary file opens | Keyboard and back belong to the host | Arbitrary intent filters and incoming shares |
| Expo web · output, bundler, Firebase, dangerous options, bar style, splash | Web writer and launch art | Build and service configuration, unsafe switches and browser chrome | Legacy splash sizing |
| Expo web · name, short name, language, description, scope, colours, display, start URL and orientation | Title, package description, language, orientation and web fields | — | Direction, separate favicon and preference for related native apps |
| [MAUI project properties](https://learn.microsoft.com/en-us/dotnet/maui/deployment/visual-studio-properties) · shared title, id, GUID, display version, application version, targets and minimums | Title, id, package version, build and minimums | Compiler target frameworks | Windows product GUID for installers |
| MAUI · assembly name, namespace, compiler switches, architecture, diagnostics, output, events, strong naming and code analysis | Package name | Compiler, build jobs and editor | — |
| MAUI · package id, title, version, authors, company, product, description, copyright, links, icon, readme, tags, notes, licence and symbols | Package metadata, icon and licence assembly | Publishing a library, its symbols, repository and release metadata | Publisher attribution on the installed product |
| MAUI Android · manifest name, package, icon, theme, versions and install location | Identity, icon, versions and launch appearance | Target SDK selection | Install location and a native theme resource |
| MAUI Android · package format, fast deployment, ABIs, incremental build, dex, shrinking, compression, instrumentation, tracing, runtime, trimming, Java and signing | APK and external signing in pack | Compiler, runtime, debugger and SDK build options | Store bundle selection |
| MAUI iOS · linking, optimisation, symbols, runtime, signing, profile, entitlements, debug, IPA, on-demand resources and launch | External identity and profile, declared rights | Compiler, provisioning automation, debugger, launch arguments and environment | On-demand resource tags, order and delivery |
| [MAUI single project](https://learn.microsoft.com/en-us/dotnet/maui/fundamentals/single-project) · images, icon, splash, fonts, raw assets and native resources | Icon, launch and assets | Loading fonts belongs to the app | Resource rules by density and target |
| [Tauri configuration](https://v2.tauri.app/reference/config/) · product, id, version, binary name, build, plugins | Title, id, package name and version | Development server, front end, runner, watches, features, command removal, build hooks, runtime linkage and plugins | Independently named executable |
| Tauri app · protocol host, directories, GTK id, private APIs, global binding, security, tray and windows | Installed id | Webview protocol, paths, flags, capabilities, asset scope, remote origins, CSP, headers and script rules belong to the host. Window geometry, creation, style, events, webview state, effects and tray belong to UI code | — |
| Tauri bundle · active, targets, metadata, licences, icons, resources, associations, arguments, external binaries, updater and local build tools | Pack target, category, description, licence, icon, assets and extensions | Update and build machinery | Copyright, publisher, home page, long description, helper binaries, MIME types, UTI declarations, roles, ranks and custom actions |
| Tauri Android and iOS · SDK minimum, version code, increments, debug suffix, build, team, plist, frameworks and template | Minimums, explicit build, variant suffix and plist | Automatic increments, team selection and project templates | Embedding extra frameworks |
| Tauri Mac · name, version, minimum, entitlements, plist, files, frameworks, exception domain, hardened runtime, signing, provider and disk image | Identity, build, minimum, assets, entitlements, plist, signing at pack time | Account details, notarisation and DMG layout | Frameworks and scoped network exceptions |
| Tauri Linux · AppImage, deb, RPM and Pacman | Linux archive, optional AppImage | Manager-specific versions, dependencies, replacements, scripts, compression and templates | Extra files and media runtime selection |
| Tauri Windows · runtime, upgrades, certificates, timestamping, webview install, NSIS and WiX | Native zip and library checks | WebView distribution, installer templates, hooks, languages, artwork and install policy | Windows signing and upgrade identity |
| [Flutter pubspec](https://docs.flutter.dev/tools/pubspec) · package identity, SDK, publishing and dependency groups | Package metadata and dependencies | SDK and registry policy | — |
| Flutter · assets, flavours, transformers, fonts, shaders, licences, Material icons, generation and config flags | Visible assets, licences, variants and local default | Transforms, fonts, shader compilation, code generation, SDK flags and tool integration | Assets selected per variant |
| Flutter · deferred components, libraries, modules and plugins, per-platform classes, FFI and shared sources | Package requests and target selection | Language bindings, source selection, plug-in registration and embedding type | Deferred delivery |
| Flutter [Android](https://docs.flutter.dev/deployment/flavors) and [Apple](https://docs.flutter.dev/deployment/flavors-ios) flavours · id, label, icon, active flavour | Variants and `appVariant()` | Build configurations, native schemes, service endpoints | — |
| [Capacitor config](https://capacitorjs.com/docs/config) · id, name, web directory, logs, user agent, colour, zoom, focus and Cordova inclusion | Id, title and launch colour | Page location, logging, embedded browser behaviour and Cordova | — |
| Capacitor Android · project path, flavour, minimum webviews, input, mixed content, debugging, bridge and service workers | Variant | Embedded browser, paths, provider choices and input handling | — |
| Capacitor iOS · path, build scheme, content, scroll, preview, navigation, notifications, linker flags and Swift package settings | Variant and notification rights | Native project, embedding behaviour, event handling and package manager | — |
| Capacitor build options · keystore, alias, passwords, release type, signing type, style, certificate, profile and export method | External signing inputs to pack | No password field, signing automation outside the file | Export formats |
| Capacitor · server, Cordova, plugin inclusion and settings, missing plugins, cookie and HTTP patches, system bars, symlinks and module aliases | Package graph, explicit removal and missing dependency errors | Development URLs, navigation, origin rules, local errors, bridge and plugin runtime, viewport, linking and aliases | — |

The first gaps worth closing are precise file associations for a desktop
editor and incoming shares for a notebook. Reserve `associations` and
`parts` for those. A feature that needs its own build or delivery policy
should get a separate design before it adds another field here.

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

1. Read and print all four examples. For Field Notes compare the Swedish
   title and camera prompt on a regional device. Remove the camera in dev
   on the web and check that no translation brings it back. Check that
   only store claims the associated domain. Try a misspelt permission,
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

### For the Android writer

Notes from the reading of step 1, each to be checked against Android's
current pages when the writer is built.

- Write the variant as `<meta-data android:name="velvet.variant"
  android:value="=<name>"/>` in the activity. The `=` keeps a name of
  digits a text.
- A permission implies hardware features that Play treats as required.
  Write each implied `uses-feature` with `required="false"` unless a
  package requires it. This needs a table beside the permissions.
- Android's own prompt shows no sentence of the app's. Say in the plan
  that the sentence is not shipped there.
- One of our names can be several permissions that differ by version:
  location, bluetooth, notifications and photos. Prefer the system's
  photo picker, which needs none. Leave `localNetwork` out where Android
  has no such permission.
- Settle who asks for network access: every app, or the packages that
  use it in their `app.needs.velt`.
- Refuse the `manifest.application` attributes our host relies on, and
  `debuggable` in a store copy, with the reason.
- Translated titles go into resources, not into the manifest.
