# L1: velvet/core

**Goal.** Everything a component is, for any target and with no tag in it: `component` and its context, slots, models, stores, data, `ref` and `expose`.
A server pays for none of what only a page needs.

**Folder:** `packages/core`. **Uses** `velvet/reactive/frame` alone. **Check:** `scripts/quick.sh core`.

## What is there

The types are frozen and most of the code behind them is written: `component.velt` (the context as a struct with getters, slots, `Made`), `out.velt`
(what a target supplies, ten members), `inject.velt` (stores, `Last`), `data.velt` (a load's steps), `model.velt`. Green: 16 tests on a target of lines
(`tests/lines.velt`, all that a target has to be), 100,000 requests that leave nothing (`tests/blocks.velt`), and the types' promises (`common/types`).

## What to do

1. **Read every doc comment against the tests** and write the test where there is none: `watch`, `provide` of a second value for the same name, `key`,
   `Made.start` with other props, `expose`, `modelOf`.
2. **What the kept targets share.** A page's half is TypeScript, but a window and a terminal both need: props as one object whose fields are the newest, a new
   function in an `on…` prop that is no reason to render, what `errorScope` does around a render, a model that a parent's new function goes on with.
   `packages/native/src/{props,model,slots,errors,life,mount,hook}.velt` have all of it, well tested, with variables of the module that have
   to go into an `Out`. Move what can be moved, with its tests, in small steps that keep `scripts/quick.sh native` green.
3. **`slots` without an `any`.** `slotsOf` goes through one, and that makes every read of a typed object in the program dearer.
4. **The page's request ends in one place** (rule 9): give a server one function that makes a `Last`, runs the request and ends it on every way out, and
   make that the only way to have one there. L3 uses it.

**Common apps:** all of them, through the targets. Yours by name: `slots`, `props`, `model`, `inject`, `store`, `children`, `faults`, `late`.

**Budget:** `server small` and `server deep` in `common/budgets.txt`. A component costs what it takes out of its context, nothing more: a new name in the
context is a getter, never a field.

## Traps

- Two stores that need each other never end: `Last.inject` throws and names both. Keep that.
- A store that keeps the `signal` it was made with makes a ring with its `Last`. `Last.end()` cuts it.
- `new Proxy` anywhere in a program changes how all its objects are read. Nothing that a server imports may reach one: `frame/objects` is imported by
  kept targets by themselves.
- A struct can't extend a struct: a target's own context lists the 17 names, one line each (`target.velt`).
- `async` methods: README, "Gaps in Velt".
