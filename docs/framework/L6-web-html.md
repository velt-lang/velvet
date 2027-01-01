# L6: velvet/web/html

**Goal.** The types of HTML's tags, attributes and events, one text for the server, the page and `tsc`: what is wrong is refused where it is written, and a page that
is written well can be read aloud.

**Folder:** `packages/web-html`; types, and the class `Html`. **Uses** `velvet/core`'s types. **Check:** `scripts/quick.sh web-html core` (`common/types` has what must be refused).

## What is there

`src/lib.velt`: all elements of the standard, their attributes in the first draft, handlers that get the few fields of an event that a server's file may name.
`for_tsc.py` writes `packages/web/browser/jsx-runtime.d.ts` from it: run it after every change, and never edit that part by hand.

## What to do

1. **Attributes by the standard,** each tag its own: https://html.spec.whatwg.org/multipage/indices.html. Choices as choices (`type`, `loading`, `rel` with its words), numbers as
   numbers, truths as truths. `data-*` and `aria-*` are open.
2. **Events:** the type of each by its name, `currentTarget` by its tag (`e.currentTarget.value` on an input, not on a `div`).
3. **ARIA:** `role` as a choice, `aria-…` by name with their values.
4. **More of SVG,** when somebody needs it: `foreignObject`, `pattern`, `marker`, filters. `animate`, `set`, `animateMotion` and `animateTransform` stay out: they write into another
   element's attribute, and `<a><animate attributeName="href" values="javascript:…"></a>` runs at a click in Chromium, `<set … to="…">`, `from` and `by` too. Who adds them has to refuse an
   `attributeName` that is an address, also out of a spread.
5. **What only reading finds,** as a check in development builds, by L4: an image without `alt`, a button without a name, a label that is nobody's. Write the list and the
   reason for each: [L6-reading.md](L6-reading.md).
6. **What another package adds:** a tag of its own (`<my-map>`) by `declare module`, tried for Velt and `tsc`.

**Common apps:** all of them compile; `foreign` has a spread of names that nobody checked.

**Budget:** `hello check` in `common/budgets.txt`: types cost every check of every app. Measure after each step.

## Traps

- Velt and `tsc` have to agree: put each case into `common/types/both` and `common/types/wrong`.
- `IntrinsicElements` has to stay an `interface`, or nobody can add to it.
- A type made of `Omit` and `&` for each of 110 tags is slow to check: written out it is quick.
- `class`, not `className`; `for`, not `htmlFor`.
