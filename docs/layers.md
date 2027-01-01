# Layers

Which package may use which. From the bottom up; each uses only what stands below it or beside it in its own row, never what is above, and
never in a circle.

| # | Layer | Packages | May use |
|---|---|---|---|
| 1 | **Ground:** no window, no GPU: works something out, reads files, starts programs | `math` `fine` `threads` `reactive` `layout` `a11y` `files` `packs` `physics` `ways` `levels` `lsp` `textmate` `code-json` | 1 |
| 2 | **System:** what an operating system does, in Velt's words | `platform` `gpu` `text` `media` `sound` `web` | 1, 2 |
| 3 | **Pictures:** draws, and knows no page and no game | `scene` `scene3d` `materials` `particles` `plants` `ragdoll` `characters` | 1 to 3, not `platform` |
| 4a | **Pages** | `core` `velvet/native` `kit` `canvas3d` `code` `code-languages` | 1 to 3, 4a |
| 4b | **Games** | `game` `crowd` `figure` `water` `sequences` | 1 to 3, 4b |
| 5 | **Tools:** look into a page or a game, or change it | `devtools` `tune` `workbench` `level-view` | 1 to 5 |
| 6 | **Apps** | everything in `apps/`, and `heapcount` | all |
| T | **For tests:** what they draw into and compare with | `golden` `testkit` | 1 to 4a, T |

- **Pages and games don't know each other.** An app without 3D fetches no physics, a game without pages no layout, unless
  it has `devtools`. `canvas3d` is where a page shows a world, `devtools` where both are looked into.
- **Code of a system** (C, Objective-C) is in row 2 and in `files`, which maps files into memory. `heapcount`, which is ours, has some to count with. Nowhere else.
- **An app of pages names `velvet/native`**, and `kit` if it wants components with a look. **A game names `game`, `platform`, `gpu` and `scene3d`**, then what it has:
  `physics`, `levels`, `sound`, `particles` …
- **Packages import `velvet/native`**, which is `core` under the name the compiler looks for. Only packages that need more of it than an
  app does import `core`.

## For whom

| | Packages | What that means |
|---|---|---|
| **Users** | rows 1 to 4, `devtools`, `tune` | Published. A change that breaks somebody's code is told of |
| **Users' tests** | `testkit`, `golden` | Published. Every package's and app's `tests`, `bench` and `tools` may use them, no `src` but theirs |
| **Whoever builds an editor, or a plugin of ours** | `workbench`, `code-languages`, `level-view` | Published with the rest, and young: may change with each version |
| **Us** | `heapcount` | Not published yet. What ships of it is the counter alone, which an app takes into its tests; its own tests count our packages |

## Rules

1. No dependency upward or to the other half of row 4, no circle. What only tests use is no circle: those of `text` use `golden`, and
   one day those of `core` may use `testkit`.
2. What `package.velt` names is used, and what is used is named. `allowNative` names only packages with code of a system.
3. What only tests, benches and tools use is no dependency of what ships, also in an app: it stands in `devDependencies`. A type that `src` hands on counts as used by `src`.
4. No `src` of a package or an app knows a folder of this repository. An app finds its files beside itself, or is told where they are.
5. Nothing under `packages/`, tests and benches too, reads an app: what counts or measures an app stands in that app. And no file of an app
   imports one by a path out of its folder: an app is a project that uses Velvet as anybody does.
6. A new package gets its place in this table in the same commit.

`scripts/layers.pl` reads the table and checks all of it, in `scripts/check.sh`. What was wrong when it came is in `scripts/layer-faults.txt`,
each line with what takes it away. The list only gets shorter.

## Judged

- **`figure` and `water` need `game`: stays.** Each is a `Part`, which a game takes in with one line and which then gets its turns, its pauses
  and its end. A skeleton alone is `ragdoll` with `scene3d`, a row lower, and needs neither.
- **`game` needs `platform`: stays.** It turns keys and pads into actions and runs in a window. `Part` names only the type `Event`. A package of
  events alone below both would cut it, and `platform` could hand its names on, so nobody's code would change if it is ever wanted. Today it
  would win nothing: whoever shows a figure has a window.
- **`devtools` stays one package.** Its three entries need different things: the overlay `velvet/native`, `/scene` also `game`, `physics` and
  `scene3d`, `/view` alone `canvas3d`. A game's figures are written with `velvet/native`'s text, so a game with `/scene` has `velvet/native` anyway;
  `canvas3d` is what it fetches for nothing, 2,900 lines without code of a system. An app with only the overlay fetches the 3D packages too.
  A split at `/scene` would mend that and gives users a new name: to be done when what they fetch is measured and is too much.
- **`tune` is for users:** `<Tune>` stands in their own app while they work on it. **`testkit` too:** it is how they test a page.
