# L11: the native example, and components without tags

**Goal.** Proof of "one core, many targets" in the form that others will use: an app in a window written like the shop, and one package of components without a tag that
runs unchanged in the shop, in the window and in a server's HTML.

**Folder:** `apps/<its name>`, and `packages/<its name>` for the components without tags, with a row in `docs/layers.md`. It needs a whole checkout. **Check:** `scripts/quick.sh native`,
`scripts/dev.sh build <app>`.

## What is there

`common/native`: the common apps in a window that is never shown (`Stage`), with a JSX runtime of the tests that gives a few HTML tags a meaning there. It is no model for an app.
`common/types/both/list.tsx`: a component without tags that Velt and `tsc` read alike. `apps/hello`: an app in the outside form, by version and not by path.

## What to do

1. **The package without tags** first: a list one can choose from with the keys. It has the state, the keys, what is chosen; how a row looks is a slot. Its JSX has only components
   and slots (`jsxImportSource` `velvet/core`).
2. The same in the shop and in the window; its tests run on `packages/core/tests/lines.velt` as well.
3. **The app:** the shop's list and basket in a window, sharing the shop's stores as a package or a copy, whichever turns out to be honest. Say what couldn't be shared and why.
4. In the outside form (`scripts/outside-test.sh`): what a stranger would write after installing Velvet.

**Common apps:** `slots`, `rows`, `store`, `children` on `native`.

**Budget:** the window's own (`docs/epics`), and no more than one block for a component without tags that has no state.

**Not met, and not this lane's to mend.** Blocks that stay for a row in a window (a debug build, each kind in a run of its own, 100 rows grown to 200 after one
warm-up): a `<text>` written out 31; a window's component around it 46; a component of the core with a function as a prop around it 51; a row of
`Choice` 54. So a window's component by itself costs 15 blocks, one of the core 5 more, and the list 3 of its own. Drawn again: none more. It waits until the
framework is on `main`.

## Traps

- No set of tags is common to a window and a page, and none is promised. Where a component needs a tag, it isn't for every target.
- In a window `onMounted` comes after the first layout, when sizes are known; in a page before painting.
- After an `await` in a handler a page has shown what was written before; a window may not have.
- Which stores live as long as the app and which as long as a window: the store's place decides, not who asked.
