# L6: velvet/web/html

**Goal.** The types of HTML's tags, attributes and events, one text for the server, the page and `tsc`: what is wrong is refused where it is written, and a page that
is written well can be read aloud.

**Folder:** `packages/web-html`; types, and the class `Html`. **Uses** `velvet/core`'s types. **Check:** `scripts/quick.sh web-html core` (`common/types` has what must be refused).

## What is there

`src/lib.velt`: all elements of the standard, each with the type of its attributes; handlers that get the few fields of an event that a server's file may name.
The types by concern: `global.velt` (every tag's, and the choices that several share), `content.velt`, `embedded.velt`, `forms.velt`, `svg.velt`, `svg-filter.velt`, `element.velt` (what a `ref` has),
`event.velt`. `for_tsc.py` writes `packages/web/browser/tags/*.d.ts` from them, a file for a file: run it after every change (`--check` says whether they are up to
date), and never edit those by hand.

**Done of step 6:** a package adds a tag with `declare module "velvet/web/jsx-runtime" { interface IntrinsicElements { "my-map": Attributes<UiElement> & { … } } }`, one text for
both checkers (`common/types/both/own-tag.tsx`; a server writes it: `written/own-tag.velt`). `tsc` checks the tag's attributes by that type, and refuses a tag that nobody
added. Velt takes a tag with a `-` in its name, and all its attributes, as they are: a handler there names its event itself.
`Attributes` has no `children`: the package says what its tag holds, `children?: string` for a text, `children?: Child | Child[]` (`Child` of `velvet/core`) for
elements; without it `tsc` refuses `<my-box><p>…</p></my-box>`. A package names its tags with a prefix of its own, as custom elements do anyway: where two packages
add one tag with two types, `tsc` keeps the first and says so in the second package's file, which an app may never see, and Velt checks neither.

**Done of step 4:** `pattern`, `marker` (with `marker-start`, `-mid` and `-end` on what is drawn), `foreignObject`, and `filter` with the steps that blur, move, colour and join
(`svg-filter.velt`). A filter's tags have no handler and no `aria-…`: none is drawn by itself, and every app's check reads these types. **Left of it:** `feImage`, which loads
an address, the lights and `feConvolveMatrix`, when somebody needs them.

**Done of step 3:** `aria.velt`: `role` is one of ARIA 1.2's roles, and 49 `aria-…` have their values: a truth (also "true" and "false"), words, a number, a text. An
`aria-…` that isn't named is still open. **Left of it:** `tsc` checks their values; Velt checks `role` alone, since it takes every attribute with a `-` in its name as it is,
also one that has a type (README.md, the gaps). Which `aria-…` a role may have is for step 5, what only reading finds.

**Done of step 2:** `handlers.velt` has every tag's handlers, each with the event that its name says (`event.velt`: `UiMouseEvent`, `UiKeyEvent`, `UiInputEvent` …), and
`currentTarget` is the tag's element (`element.velt`). Those that only some tags have stand with those tags. **Left of it:** what is dragged, copied or touched (`dataTransfer`,
`clipboardData`, `touches`) has no name yet: say which when somebody needs one. A handler that is written apart for a wider event or element than the tag's is taken by
`tsc` and refused by Velt (README.md, the gaps): give it the element as a parameter, and call it in the tag.

**Done of step 1:** every tag's attributes by the standard's index, choices, numbers and truths. **Left of it:** `rel`, `sandbox` and `sizes` are texts still (a list of
words needs both writers to join one); a form's `method` is a text until `velvet/rpc` hands it on as a choice; `srcdoc` is left out on purpose.

## What to do

1. **Attributes by the standard,** each tag its own: https://html.spec.whatwg.org/multipage/indices.html. Choices as choices (`type`, `loading`, `rel` with its words), numbers as
   numbers, truths as truths. `data-*` and `aria-*` are open.
2. **Events:** the type of each by its name, `currentTarget` by its tag (`e.currentTarget.value` on an input, not on a `div`).
3. **ARIA:** `role` as a choice, `aria-…` by name with their values.
4. **More of SVG,** when somebody needs it. `animate`, `set`, `animateMotion` and `animateTransform` stay out: they write into another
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
- `url(...)` in `fill`, `stroke`, `mask`, `clip-path`, `filter`, `marker-start`, `marker-mid`, `marker-end` and `cursor` of an SVG loads from that address: the server and
  the page write it as it stands, so a value that somebody else chose is checked by the app before it goes there, the same as with `style`.
- **Names are HTML's** on a page's tags, in small letters as the standard has them: `class`, `for`, `tabindex`, `readonly`, `maxlength`, `colspan`; an event's handler is
  `onClick`. Who writes `tabIndex` gets an error that names `tabindex`. (A window's tags and the props of components aren't HTML: they stay in camelCase.)
