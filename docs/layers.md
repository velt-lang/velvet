# Layers

Which package may use which. From the bottom up; each uses only what stands below it or beside it in its own row, never what is above, and
never in a circle.

| # | Layer | Packages | May use |
|---|---|---|---|
| 1 | **Framework:** signals, and what a component is; knows no system, no card and no element | `reactive` `core` `use` `router` `rpc` `session` `web/html` `headless`; later `velvet` | 1 |
| 2a | **Ground:** no window, no GPU: works something out, reads files, keeps threads busy | `math` `threads` `layout` `a11y` `files` `packs` `app` | 1, 2a |
| 2b | **Platforms:** where an app of ours runs: what macOS, Windows, Linux or a page of a browser gives it, in Velt's words; iOS and Android come here | `platform` `wasm` | 1 to 2b |
| 3a | **Engine:** with code of a system: the card, letters, images and sound | `gpu` `text` `media` `sound` | 1, 2a, 3a |
| 3b | **Engine, what a frame shows:** in two dimensions | `scene` `pictures` | 1, 2a, 3a, 3b |
| 4a | **3D, the ground:** no window, no GPU | `3d/fine` `3d/physics` `3d/ways` `3d/levels` | 1, 2a, 4a |
| 4b | **3D, pictures:** a world and what one puts into it; knows no page and no window | `3d` `3d/materials` `3d/particles` `3d/plants` `3d/ragdoll` `3d/characters` `3d/sequences` `3d/level-view` | 1, 2a, 3a to 4b |
| 4c | **Games** | `3d/game` `3d/game/thumbs` `3d/crowd` `3d/figure` `3d/water` | 1 to 4c |
| 5a | **Renderers of text and pages:** what a tag is in a server's answer and on a web page, later in a terminal; fetches no engine and no code of a system | `web/ssr` `web` `web/router`; later `terminal` | 1, `web` also `web/ssr`, `web/router` also `web`, `web/router` also `web/ssr` |
| 5b | **Renderers with the engine:** a tag is an element in a window of ours | `native` `native/router` | 1 to 3b, `native/router` also `native` |
| 6a | **On top, the ground:** what an editor knows, and no element of it | `code/json` `lsp` `textmate` | 1, 2a, 6a |
| 6b | **On top** | `kit` `canvas3d` `code` `code/languages` | 1 to 4b, 5b to 6b |
| 7 | **Tools:** look into a page or a game, or change it | `devtools` `tune` `workbench` | 1 to 7 |
| 8 | **Apps** | everything in `apps/`, and `heapcount` | all |
| T | **For tests:** what they draw into and compare with | `golden` `testkit` | 1 to 6b, T |

A name in the table is what stands behind `velvet/`: `kit` is the package `velvet/kit`. Those after "later" have their place already, and no package yet.

- **Renderers don't know each other,** and none is below another: an app for one fetches nothing of the others. What they share goes into the framework or the engine.
  **One exception, `web` uses `web/ssr`:** a component for a page and a server has one import, `velvet/web`, and on a server its `component` and its tags are
  `web/ssr`'s. Without it every such file would have to say which of the two it is for, and be for one alone. Of `web/ssr` a page's script gets nothing.
- **`velvet/web/html`** has the tags of a page, their attributes and events, as types, and the class `Html` that `web` and `web/ssr` both write to; it is published for those two, and no app names it. **`velvet/web/ssr`** is a renderer beside `web`,
  whatever its name begins with: it may use `core` and `web/html`, never `web`. So `velvet/web` can have no `src/ssr.velt`, no `src/html.velt` and no such folders.
  (`velvet/web/page` is no package: it is the module `src/page.velt` of `velvet/web`.) **`velvet/web/router`** is one, so that a page without a router takes none in; what is for one half alone is in
  `velvet/web/router/page` and `velvet/web/router/ssr`.
  **`velvet/native/router`** is one for the same reason: a window without a router takes none in, and `velvet/native` doesn't name it.
- **`velvet/web` and `velvet/wasm` are two things.** `web` is a renderer, whose tags are the page's own elements. `wasm` is a platform: with it an app of `velvet/native` runs in a page, and draws itself.
- **Pages and games don't know each other.** An app without 3D fetches no physics, a game without pages no layout, unless
  it has `devtools`. `canvas3d` is where a page shows a world, `devtools` where both are looked into.
- **Code of a system** (C, Objective-C) is in `platform`, in row 3a and in `files`, which maps files into memory. `heapcount` has some to count with. Nowhere else.
- **An app of pages names `velvet/native`**, and `velvet/kit` if it wants components with a look. **A game names `3d/game`, `platform`, `gpu` and `3d`**, then what it has:
  `3d/physics`, `3d/levels`, `sound`, `3d/particles` …
- **The folders** are flat: `velvet/3d/water` lies in `packages/water`. A name that begins with another's is no part of that package. A package has no module where another's name leads: with
  `velvet/3d/fine` there can be no `src/fine.velt` in `velvet/3d`.

## For whom

| | Packages | What that means |
|---|---|---|
| **Users** | rows 1 to 6b, `devtools`, `tune` | Published, but for those of the last row. A change that breaks somebody's code is told of |
| **Users' tests** | `testkit`, `golden` | Published. Every package's and app's `tests`, `bench` and `tools` may use them, no `src` but theirs |
| **Whoever builds an editor, or a plugin of ours** | `workbench`, `code/languages`, `3d/level-view` | `3d/level-view` is published, and young: may change with each version |
| **Users' tests of memory** | `heapcount` | Published. What ships of it is the counter alone, which an app takes into its tests; its own tests count our packages |
| **Not published today** | `packs`; the editor's `code` `code/json` `code/languages` `lsp` `textmate` `workbench` `tune` | `private: true`, whatever the rows above say of them, until the owner decides. What each would lack: [the day of publishing](epics/E15-publish-day.md#what-stays-private) |

## Rules

1. No dependency on a row that the table doesn't allow, no circle. What only tests use is no circle: those of `text` use `golden`, and
   one day those of `native` may use `testkit`.
2. What `package.velt` names is used, and what is used is named. `allowNative` names only packages with code of a system.
3. What only tests, benches and tools use is no dependency of what ships, also in an app: it stands in `devDependencies`. A type that `src` hands on counts as used by `src`.
4. No `src` of a package or an app knows a folder of this repository. An app finds its files beside itself, or is told where they are.
5. Nothing under `packages/`, tests and benches too, reads an app: what counts or measures an app stands in that app. And no file of an app
   imports one by a path out of its folder: an app is a project that uses Velvet as anybody does.
6. A new package gets its place in this table in the same commit.

`scripts/layers.pl` reads the table and checks all of it, in `scripts/check.sh`. What was wrong when it came is in `scripts/layer-faults.txt`,
each line with what takes it away. The list only gets shorter.

## Judged

- **`3d/figure` and `3d/water` need `3d/game`: stays.** Each is a `Part`, which a game takes in with one line and which then gets its turns, its pauses
  and its end. A skeleton alone is `3d/ragdoll` with `3d`, a row lower, and needs neither.
- **`3d/game` needs `platform` and `gpu`: stays.** It turns keys and pads into actions, runs in a window, and goes on with another graphics card where one went away. `Part` names only the type `Event`. A package of
  events alone below both would cut it, and `platform` could hand its names on, so nobody's code would change if it is ever wanted. Today it
  would win nothing: whoever shows a figure has a window.
- **`devtools` stays one package.** Its three entries need different things: the overlay `native`, `/scene` also `3d/game`, `3d/physics` and
  `3d`, `/view` alone `canvas3d`. A game's figures are written with `native`'s text, so a game with `/scene` has `native` anyway;
  `canvas3d` is what it fetches for nothing, 2,900 lines without code of a system. An app with only the overlay fetches the 3D packages too.
  A split at `/scene` would mend that and gives users a new name: to be done when what they fetch is measured and is too much.
- **`tune` is for users:** `<Tune>` stands in their own app while they work on it. **`testkit` too:** it is how they test a page.
