# L1: velvet/core

**Goal.** Everything a component is, for any target and with no tag in it: `component` and its context, slots, models, stores, data, `ref` and `expose`.
A server pays for none of what only a page needs.

**Folder:** `packages/core`. **Uses** `velvet/reactive/frame` alone. **Check:** `scripts/quick.sh core`.

## What is there

The types are frozen and most of the code behind them is written: `component.velt` (the context as a struct with getters, slots, `Made`), `out.velt`
(what a target supplies, ten members), `inject.velt` (stores, `Last`), `data.velt` (a load's steps), `model.velt`. Green: its tests on a target of lines
(`tests/lines.velt`, all that a target has to be), 100,000 requests that leave nothing (`tests/blocks.velt`), and the types' promises (`common/types`).

## What to do

1. **What the kept targets share** lies in `src/stays`, moved there from the window with the lane for the native target: props as one object, a new function in an
   `on…` prop, what `errorScope` does around a render, models that go on. Its variables of the module have to go into an `Out`, in small steps that keep
   `scripts/quick.sh native` green.
2. **`slots` for a target that stays.** One that shows once has them typed (`slotsOnce`), by the bounds of the context's type parameters; one that stays reads them itself.
   `propsOf` goes through an `any` for a model given as a function: it takes the props name by name, for the reasons in README, "Gaps".
3. **The end of a request** is a server's to see to (`pageResponse` and `pageText` end their `Last` on every way out, L3); the core has only to leave nothing then.

`tests/kept.test.velt` has `watch`, a key that changes, models that write, and `expose`. It is red until `velvet/reactive/frame` has its graph; over a small graph made for
the purpose it was green.

**Data that is another one now:** `refreshLoads(["books"])` (`refresh.velt`) asks anew for what is shown and covered by a key. A target that keeps what it shows tells it of each
load with `addLive`; a server tells it of none.

**One question for a key.** Who wants the same key (and type) at one time waits for one question, in an app or in one request (`question.velt`, `Last.loads`). The loader of who came first is
asked. Nothing is kept: one that comes after the answer asks anew. A `refresh()` of one replaces the question for all who wait, and who waits no more leaves it; with the last of them it is
aborted. So a component that goes and comes back at once asks twice, and the first question is aborted.
One key, one type: that is the app's to keep. In Velt two types under one key are two questions; a page knows no types, so there both get the answer of the first.

**Whose JSX a file is.** What a component is made with says for whom it is, and the JSX source (`jsx.importSource` of the package, or `/** @jsxImportSource … */` at the top of a
file) says which components may be tags in it:

| Source | Tags | Components that may be tags |
|---|---|---|
| `velvet/core` | none | the core's |
| `velvet/web` | HTML's | the core's, `velvet/web`'s: for a page and a server |
| `velvet/web/page` | HTML's | these, and a page's own, `velvet/web/page`'s |
| `velvet/web/ssr` | HTML's | the core's, `velvet/web`'s, and a server's own |
| `velvet/native` | a window's | the core's and a window's |

**Common apps:** all of them, through the targets. Yours by name: `slots`, `props`, `model`, `inject`, `store`, `children`, `faults`, `late`.

**Budget:** what `velvet/native` uses of it costs nothing against today's window, in sum with L2 and the window's own lane. `server small` and `server deep` in `common/budgets.txt`. A component costs what it takes out of its context, nothing more: a new name in the
context is a getter, never a field.

## Traps

- Two stores that need each other never end: `Last.inject` throws and names both. Keep that.
- A store that keeps the `signal` it was made with makes a ring with its `Last`. `Last.end()` cuts it.
- `new Proxy` anywhere in a program changes how all its objects are read. Nothing that a server imports may reach one: `frame/objects` is imported by
  kept targets by themselves.
- A struct can't extend a struct: a target's own context lists the 17 names, one line each (`target.velt`).
- `async` methods: README, "Gaps in Velt".
