# L3: velvet/web/ssr

**Goal.** A server writes the same components as HTML: straight to its output, at once or in parts, safe with anybody's text, on every core.

**Folder:** `packages/web-ssr`. **Uses** `velvet/core`, `velvet/web/html`; never `velvet/web`. **Check:** `scripts/quick.sh web-ssr`.

## What is there

Types and signatures (`src/`), 7 tests of answers (`tests/page.test.velt`), and in `common/whole/server/src` a server that has every common app green and is
far over its budget, as it makes an object of each element. **Its JSX runtime isn't the way; its data, holes, scopes and stream are** (`cx`, `settle`, `render`,
`scoped`, `component`: some 500 lines). The study these came from is `poc/ui-ssr/b/ui/src` in Velt's repository; it writes directly and is within budget.

Needs a Velt that writes JSX to an `Out`. Until you have it, write what needs no JSX: the texts, the stream, the head.

## What to do, in this order

1. **The writer:** `text`, `child`, attributes, `model` on every kind of input (`value`, `checked`, `selected`, a textarea's text). `plain.velt` of the
   study looks at 16 bytes at once whether a text needs escaping.
2. **Change the line `server` in `common/targets.txt`** as soon as `counter` is green, and turn the others green.
3. **Data and streaming.** What `useData` needs is waited for; with `{ late: true }` the page goes out first and each part after it in the same answer. All loads
   start at once.
4. **Error scopes,** also for what fails after its data has come, in the page and later.
5. **Head and answer:** title, meta, status, headers, redirect; only until the first part is sent.
6. **One function runs a request:** it makes the `Last`, writes, and ends it on every way out: sent, failed, thrown before anything was sent, left by the
   browser in the middle, its last late part done. It is the only way to have a `Last` on a server. `common/server/many.velt` counts what 30,000 of them leave.
7. **In development** the app may name a CSS tool, as a list of arguments (`["tailwindcss", "-i", "in.css", "-o", "out.css", "--watch"]`), never a line for a
   shell. It is started once for each `velt dev`, not at each restart of the app, and ends with it; a `.css` file that changed reaches the page without a reload.
   Nothing of it is in a release. If "once" needs something of Velt, say what before building it.

**Common apps:** all, `written`: the first tree, without a script. Then L4's `takeover` runs on your HTML.

**Budget:** `server list`, `small`, `deep`, against the same pages by hand. `scripts/budgets.sh server` counts instructions, so any machine will do.

## Safety

`foreign` has text that ends an attribute, a tag, a comment and a script, in every place it can stand. Besides: JSON in a script needs `<` as `\u003c`; an
attribute's name from a spread may be no name (left out); an address that would run a script (`links` has them all; a development build says why it was left out); a style value with
`;` or `}`; a textarea's first line break, which the parser drops; the title. What went wrong is for the server's log, never for the page.

## Traps

- `<!--id-->` marks around late parts and around a scope's fallback are what the page finds its place by: agree on every change with L4.
- A variable of the module puts all requests under one lock (rule 8). So does a `const` that holds an object, a `Map` or a regular expression.
- A regular expression for each attribute costs more than the rest of the page.
- A reader that goes away in the middle of a stream: the loads that are under way are aborted, and nobody waits for them.
