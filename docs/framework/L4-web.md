# L4: velvet/web

**Goal.** The page: it takes over what a server wrote without making one element anew, shows lists with as few moves as can be, and is small.

**Folder:** `packages/web`, its browser's half in `packages/web/browser` (TypeScript). **Uses** the names and rules of `velvet/core`, and `velvet/web/html`.
**Check:** `scripts/quick.sh web`.

## What is there

`browser/*.d.ts`: the types, for `tsc` (`web.d.ts` is `velvet/web`, `page.d.ts` is `velvet/web/page`). `src/`: the same in Velt's words. `browser/*.ts`: the page itself, 1,900 lines in small files, with every
common app green three ways, and so it stays. No file of it has the name of a `.d.ts` beside it: TypeScript would take the code for the types. (`lib.ts` is what
`index.d.ts` describes; `frame.ts` gives the page's signals the names of the shared tests.)

How it works: each JSX place is one template, made once and cloned, and an array of the values of its holes. A render gives a new array, and hole by hole
the same value is passed over. No node is compared. `transform.mjs` makes that of the JSX, with esbuild; Velt will make the script itself one day, and then only
`common/page/bundle.mjs` changes.

| File | |
|---|---|
| `signal.ts` | signals, computed values, effects and their turns |
| `jsx.ts` | what the JSX of a page is written with, and its form |
| `block.ts`, `part.ts`, `place-part.ts` | templates and their holes; what is shown |
| `component.ts`, `props.ts`, `cx.ts` | a component's life, its props, its context |
| `list.ts`, `order.ts` | rows by key, the fewest moves |
| `errors.ts`, `scopes.ts` | error scopes |
| `data.ts` | loads and their states |
| `place.ts`, `handler.ts` | an element's attribute; its handlers |
| `style.ts`, `styled.ts` | a style as an object: what is no longer given goes, and what a server leaves out is left out here; in the script only where a tag has one, or where some script of the page writes the word `style` (then a spread may hold one) |
| `spread.ts` | a spread on a tag: attributes, handlers, a `model`; in the script only where a tag has one. A style in it that is an object and has a name that nobody wrote (put together when the program runs, or come as data) is left out, and a development build says so: a server writes such a style, the page leaves what the server wrote as it is at the takeover, and a later change of it does nothing in a page for readers |
| `model.ts`, `portal.ts` | an input's two ways to a value, in the script only where a tag has a `model`; content whose place is elsewhere ([L5](L5-web-inputs.md)) |
| `sent.ts` | what the server's page brought and still sends |
| `stores.ts`, `watch.ts`, `sleep.ts`, `ref.ts` | `inject` and `provide`, `watch`, `onSleep` and `onWake`, `expose` of a context |
| `view.ts` | `numeric`, `trimmed` … |
| `nodes.ts`, `cursor.ts` | nodes made from JSX; where something goes, and the server's node that is there. The page's files work on nodes themselves, without a layer between. `Cursor` mends a page that isn't what the app makes |

## What to do

1. **Types that are true** (there): `browser/types` compares the code with `index.d.ts`, `browser/tests` are the page's own tests, in a browser. Every new name in both.
2. **Takeover** where the page differs from the server's (there): what fits is kept, what is in between or left over goes, a text and an attribute are set, and one line in the
   console says where it began. Left: the component's name in that line, which the page doesn't
   know yet; a `style` as an object and the attributes out of a spread, which aren't compared.
3. **Speed:** `scripts/budgets.sh page`. Far from the version by hand are a signal that every row reads, every tenth row and a swap.
4. **Development builds** (there) say: a list without keys; a value written in the render that shows it (the page shows the one of before); a prop that only the setup read and
   that has another value now (one whose first value is meant is called `initial…` or `default…`, and a list or an object is another one only when a plain value in it is);
   an address that was left out. Left: what only reading finds ([L6-reading.md](L6-reading.md)).
5. **Sleep and wake:** they are there, by `visibilitychange`; left is what a page is told before it is frozen.
6. **What is begun unseen** (`packages/core/src/begun.velt`, `begun.ts`) stays behind an import of its own, `velvet/web/begun`: the page's half of the router
   imports it, so an app with the router never writes it, and a page without one doesn't have its code. New there: loads that are given up are aborted.
7. **Two starts on one page,** and an app that ends while data is on its way.

**Common apps:** all, `fresh`, `takeover`, `early` and `answered` (`common/README.md`).

**Budget:** `page …` in `common/budgets.txt`; the script's size with gzip, with all names of a context in it. Times are compared with `common/bench/hand.js` in the same browser, in turn.

## Traps

- The parser joins texts that stand side by side and drops empty ones: on takeover a text is split, or made.
- A browser's translator takes each text out of the living page and puts a `<font>` of its own in its place. A text that is written and no longer stands in
  the page is put back where it stood (`block.ts`, `lost`): the block walks its own template to the place. Not found, and left as it is without an error: a
  text that an extension took out and put nothing for; a list whose rows are texts without a tag; the first text of a block that has no tag around it.
  `common/page/changed.sh` has a translator and what else changes a page.
- A row that moves keeps its focus by itself only with `moveBefore`. Safari has none: there the page gives it back (`nodes.ts`, `put`), and who listens hears a `focus`
  once more. Its scrolling and its frames begin anew there.
- `<circle>` in a component of its own is SVG only because of where it goes.
- What was typed or ticked before the script came counts (`early`). All of it is taken before any is shown: showing one radio button unticks another.
- What goes ends before what comes begins, but its nodes stay until the new ones are in: they say where.
- An error while something is made leaves half of it: its effects have to end too, or they go on working on nothing.
