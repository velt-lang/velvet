# L3: velvet/web/ssr

**Goal.** A server writes the same components as HTML: straight to its output, at once or in parts, safe with anybody's text, on every core.

**Folder:** `packages/web-ssr`. **Uses** `velvet/core`, `velvet/web/html`; never `velvet/web`. **Check:** `scripts/quick.sh web-ssr`.

## What is there

A server that writes: every common app is green on it (`common/ssr` starts them as a server would), and each page is the same, byte for byte, as that of the small server in
`common/whole/server`, which was there first.

| File | |
|---|---|
| `out.velt` | `ServerOut`: texts, children, attributes, a `model` on its input, what a setup asks for |
| `attributes.velt`, `plain.velt` | names, addresses and styles as HTML; whether a text needs escaping, 16 bytes at once |
| `jsx-runtime.velt` | what the compiler calls; `velvet/web` hands its own on to it |
| `component.velt`, `both.velt` | a component for a server alone, and `velvet/web`'s on a server |
| `special.velt`, `settle.velt`, `late.velt` | a setup that asked for data, a hook or an error scope; places in the page that wait |
| `head.velt`, `render.velt` | title, meta, status, redirect; the answer at once or in parts, and the one place where a request ends |

- **`jsxWriteMarkup` gets only what stands in the source:** tags, `a="text"`, text between tags. What a program works out comes through `text`, `child` and `attribute`, which
  escape. Nothing else may call `html.append` with a value.
- **A `model` is worked out at the end of its tag** (of a `<select>`, at `</select>`), since `type` and `value` may stand after it.
- **An error's message** reaches the page's script only when a render had it to show.

It needs a Velt that writes JSX to an `Out`.

## What to do

1. **In development** the app may name a CSS tool, as a list of arguments (`["tailwindcss", "-i", "in.css", "-o", "out.css", "--watch"]`), never a line for a
   shell. It is started once for each `velt dev`, not at each restart of the app, and ends with it; a `.css` file that changed reaches the page without a reload.
   Nothing of it is in a release. If "once" needs something of Velt, say what before building it.
2. **A development build** says why an address or an attribute was left out.
3. **A `<select model>` whose options come from a component that waits for data** isn't marked `selected` by the server; the page's script does it.
4. `common/server/many.velt` counts what 30,000 requests leave that ended in every way: keep it at nothing.

**Common apps:** all, `written`: the first tree, without a script. Then L4's `takeover` runs on your HTML.

**Budget:** `server list`, `small`, `deep`, against the same pages by hand. `scripts/budgets.sh server` counts instructions, so any machine will do. `server workers` is how much faster 4 workers are than one: look at it with each change (`scripts/budgets.sh workers`, half a minute).

## Safety

`foreign` has text that ends an attribute, a tag, a comment and a script, in every place it can stand. Besides: JSON in a script needs `<` as `\u003c`; an
attribute's name from a spread may be no name (left out); an address that would run a script (`links` has them all; a development build says why it was left out); a style value with
`;` or `}`; a textarea's first line break, which the parser drops; the title. What went wrong is for the server's log, never for the page.

## Traps

- `<!--id-->` marks around late parts and around a scope's fallback are what the page finds its place by: agree on every change with L4.
- A variable of the module puts all requests under one lock (rule 8). So does a `const` that holds an object, a `Map` or a regular expression.
- A regular expression for each attribute costs more than the rest of the page.
- A reader that goes away in the middle of a stream: the loads that are under way are aborted, and nobody waits for them. Each has the signal
  `gone`, which ends with the request too, however that ends. Whoever waits for something in a request does it through `arrives`.
