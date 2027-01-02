# The page's half: where each file goes

A plan, before anything moves. Today the page's half of the framework is TypeScript in `packages/web/browser` (37 files, 2,768 lines, beside the `.d.ts` for `tsc`) and `packages/router/browser`
(4 files), joined by esbuild through a list of aliases (`common/page/bundle.mjs`). `velt build --js` (it needs a coming Velt) joins nothing by aliases: a package's half for a page is the
`browser` file of a `#name` in its own `package.velt`, with the same signatures as the server's half. So each package brings both of its halves.

Decided: the page's signals go to `packages/reactive/browser`, what else knows no DOM to `packages/core/browser`; what makes or finds elements stays in `packages/web/browser`; core may not import web, and where the page's core needs
an element made, the web half gives itself to the core, as a target does in Velt. One pull request that only moves (L3+L4); the `#name`s follow when the pin knows them.

## Each file

| To | Files (lines) | What has to change in them |
|---|---|---|
| `packages/reactive/browser/`: the page's signals, which `scripts/quick.sh` runs `velvet/reactive/frame`'s tests against | `signal` (274), `state` (130), `frame` (62), `view` (37), `scopes` (30), `owner` (108) | they import only each other. `owner`'s `root: HTMLElement` becomes a type that the graph doesn't know (`unknown`): the one cut. In Velt the core has no graph of its own either, and a second `Signal` in the core would be one too many |
| `packages/core/browser/` as they are | `own-path` (64), `props` (77), `stores` (32), `watch` (14), `ref` (17), `dev` (5) | imports of the six above become `velvet/reactive/…`. (`watch` takes a type of `cx`, so it is the core's) |
| stays in core | `packages/core/browser/wire.ts` | nothing |
| core, one type less | `data` (199): `import type { Cursor }` becomes a type that the core doesn't know | one line |
| core, with the DOM taken out | `sent` (88): what a server sent, by key. Its three lines of `document` (whether the answer has ended, a late part's template, `DOMContentLoaded`) go to web and are given. `cx` (115): `onSeen` of `sleep`, `errorScope` of `errors` and `root` come from what is given | see "what web gives" |
| core and web, split in two | `component` (81), `begun` (111), `errors` (145): each is one class that is both the thing (an instance with its setup, effects and render; a page begun; an error's scope) and a `Part` that stands in the page. The thing goes to core, the `Part` stays in web and holds it | the split is the only change that is more than a move: it is a pull request of its own BEFORE the move, in `packages/web/browser`, where today's tests and the common apps hold it |
| stay in `packages/web/browser` | `nodes` (33), `cursor` (85), `part` (67), `place-part` (27), `place` (24), `order` (54), `list` (107), `block` (223), `handler` (20), `model` (50), `style` (76), `portal` (32), `jsx` (22), `sleep` (10), `transform.mjs` | imports of the files above become `velvet/core/…` |
| web | `lib` (57): `start` stays (it makes the first cursor); what it hands on of the core (`Signal`, `ref`, `numeric` …) is the core's own export then | the list of names shrinks |
| `packages/web-router/browser/` | `address` (101), `arrival` (85), `link` (24), `routing` (82) | they are `velvet/web/router`'s half, and import `velvet/router/page` already |
| stay | `packages/router/browser`: `index`, `page`, `pages`, `view`; `packages/rpc/browser`: `ask`, `errors`, `lib` | none |
| stay, for `tsc` | `index.d.ts`, `web.d.ts`, `page.d.ts`, `router.d.ts`, `page-router.d.ts`, `jsx-runtime.d.ts`, `tags/` | they describe the halves to `tsc`; their paths in the `tsconfig.json` of `common/types` and of the tests |
| stay | `tests/`, `types/` | their imports |

## What web gives to the core

Seven imports cross from a file that goes to core into one that stays in web. One object takes their place, made by `start` and kept by the first owner, so that
the core names no module of web:

| Today | Used by | In the object |
|---|---|---|
| `part(value, at)`, `patched(part, value)` of `place-part` | `component`, `begun`, `errors` | `show(value, at)`, `shown(part, value)`: put what a render gave into the page, or change what is there |
| `removeNodes` of `part`, `document.createDocumentFragment()` | `begun`, `errors` | `aside()`: a place that isn't on the page yet; `take(part)`: take a part out |
| `put` of `nodes` | `errors` | goes with the `Part` that stays in web: not needed |
| `onSeen` of `sleep` | `cx` | `seen(owner, run, hidden)` |
| `document.readyState`, `getElementById("ui" + id)`, `DOMContentLoaded` | `sent` | `ended()`: whether the server's answer has ended; `late(id)`; `atEnd(run)` |
| the types `Cursor`, `Part`, `N` | `component`, `begun`, `errors`, `data` | opaque to the core |

The server's half has such an object already: the core writes to an `Out` that a target gives it. The two won't have the same shape everywhere: `show` and `shown`
are `Out.child`, `seen` has its counterpart there, and a page begun is `Out.begins()`, which gives it whole; `aside`, `take`, `ended`, `late` and `atEnd` are the
page's own, since only a page takes a part out again or waits for the answer's end. The split's pull request names each of the nine with its counterpart or as the page's own.

## Where a page's file lies

Beside `src/`, in the package's folder `browser`, as the router's, the calls' and the core's `wire.ts` do: `packages/reactive/browser`, `packages/core/browser`. A `.ts`
below `src/` is one source for Velt and for a page (the router's `src/*.ts`): `velt check` of a package reads every one of them as a module of its own, and `velt fmt` sets
its form. A page's own file is no such source: it has constructors with a type of their own, a `Map` with more members, `__DEV__`. It was tried in `src/page/`: the
check of `velvet/reactive` was red, and 15 of the 21 files had another form than `velt fmt`'s, one of which it couldn't read at all. Beside `src/` neither looks at them; `tsc`, the joiner and the page's tests do. `any.pl` counts both folders; `function-casts.pl` is about what
a Velt program is made of, and looks at `src/` alone. When `velt build --js` is in use, a `#name` has to name its `browser` file there; that is to be tried with it.

## What it costs in the two limits

Moving files costs nothing: the same modules in another folder. The object costs: a name that crosses modules is written out where it is defined and at each use, and no
tool of ours shortens it. Nine names, some twenty uses: **150 to 250 bytes plain, 80 to 150 with gzip, an estimate** until the split is written and `scripts/budgets.sh page`
has measured it.

| | today | most | room |
|---|---|---|---|
| page script, with gzip | 9,671 (9,698 with #751) | 9,800 | 102 bytes |
| what a router adds | 7,800 | 7,800 | none |

So the split doesn't fit the page's limit by what is there, and the router's has no byte left whatever is done. Either the split pays for itself (the three classes
lose their double role: `begun` and `errors` each keep a cursor and a fragment that only the `Part` needs), or the limits are the coordinator's to move, with the figure
of the split as the reason. The order that shows it soonest: the split first, alone, measured; then the move, which must measure the same to the byte.

## In which order

1. The split of `component`, `begun` and `errors` in `packages/web/browser`, with the object that web gives: one pull request, today's tests, both limits measured.
2. The move, which changes no line but imports: one pull request by L3+L4 at the hour the coordinator names.
3. The `#name`s in `packages/core`, `packages/web`, `packages/router`, `packages/web-router`, and the fronts in Velt with the server's signatures (`unknown` in the stubs where
   the compiler takes it), when the pin has `velt build --js`. `velvet/web/jsx-runtime` gives the checked provider and all seven of `template`, `block`, `child`, `spread`,
   `model`, `style`, `attributes`. From then on `common/page/bundle.mjs` and its aliases are for the two limits alone.
   The `browser` file of the page's half is `whole.ts`, not `lib.ts`: `velt build --js` and `velt dev --js` write the modules that a file imports and add no
   import where `useData` is written, so with `lib.ts` a page that loads is told to write the name out, which it has (tried; it needs a coming Velt).
   `whole.ts` takes in what loads for every page, so a save that brings a page its first `useData` changes nothing in what is there. It goes back to `lib.ts`
   when a release written by `velt build --js` can leave out a module that nothing in the program needs. Two more things that try showed: `view.ts` had a parameter whose type Velt's
   writer wants written out (`wait = of.wait`: done), and the server's stubs repeat `model`, `elementRef` and `modalDialog` with their whole return types.
