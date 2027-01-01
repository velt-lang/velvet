# L5: velvet/web, inputs

**Goal.** Forms as one expects them: every kind of input bound to a value, validation, focus, dialogs through a portal, SVG.

**Folder:** `packages/web/browser`, the files for inputs, portal and focus; the rest there is [L4](L4-web.md)'s.
**Check:** `APPS="form model kinds portal focus dialog foreign" scripts/quick.sh web`.

## What is there

`model.ts`: `model` on text, number, checkbox (true or false, or one of a list), radio, select, textarea; on `date`, `time` and `color` as a text, on
`range` as a number, on `select multiple` as the list of what is chosen (in the options' order once somebody chose; options that come later are chosen
when they come). **A file's input has no `model`:** a browser lets nobody set it, so it would be half of one. Its files are read in `onChange`, from
the event's target; a development build says so. An element with `contenteditable` is left alone: what somebody wrote in it stays through every render
that doesn't change what the app itself put there. `portal.ts`: `Portal`, content whose place is elsewhere.

## What to do

1. **All kinds** (there; the common app `kinds`, and `browser/tests/kinds.test.tsx`): `select multiple`, `date`, `time`, `range`, `color`; `file` and
   `contenteditable` left alone.
2. **Views of a value:** `trimmed`, `numeric` and one's own (`view`) are in the core's types. Later (there, `browser/tests/writing.test.tsx`):
   `whenLeft(name)`, when the field is left or at Enter, and `debounce(query, 300)`, so long after the last key, at once when the field is left, and
   when it goes. (Not `lazy`: pages that are loaded when visited want that word.) A view carries the mark (`wait`), a view of it or on it hands it on,
   and the field keeps the time. While typed text waits, the field is its writer's: what the program writes meanwhile is shown only if it is still the
   value afterwards. What waits is taken at Enter's key (before the key's own handlers), before a later render gives another model, and when the field
   goes, also when the whole page ends: an effect on that signal then runs once more. `debounce(x, 0)` is at each key, and what is no time throws.
   What was typed into such a field before the script came waits there too, and is taken when the field is left. The common app `later` has
   `whenLeft` on every way; `debounce` is the page's own tests' alone, as the steps have no clock.
3. **A form** is `velvet/use`'s `useForm` (L17), one for every target; it has what is wrong and since when it is said (touched, tried), the whole
   form's state, sending once, and what a server answers beside each field. A page's part (there, `browser/tests/form.test.tsx`): a field of
   `{...form.field("age")}` is bound by its `model` and marks itself touched by the `onBlur` that comes with it; a number's field tells the form's model
   (`unread`) what stands in it when that is no number, in the browser's words where it has some, and once when it is one again; at the takeover a field whose text or tick in the document is another than the
   model's tells the model `wasAt()`, also through a view, after it took the value (or let it wait, for one that writes later): nobody saw that field
   left, and the form would take it for untouched; `focusWrong(form)` of
   `velvet/web` puts the focus into the first field whose name has an issue (`wrong.ts`; false on a server). The common app `fields` (there) is a form of `useForm` with a field of every
   kind, on every way: what is typed and ticked before the script is there is the form's, and the server says what it took of each field. Its button
   stands first: what a field says when it is left comes into the page on the very press that leaves it, and a button that it moved would not be pressed.
4. **Portal** as a component (there, `portal.ts`, `browser/tests/portal.test.tsx` and the common app `portal`): `<Portal to="#layer">`, a selector, and
   without one the end of the body. A place that the same render brings is found when the render is done; one that is nowhere is an error in a
   development build, and the body otherwise. In what is made before it is shown (a router's next page) the content comes when that is shown, and never
   when it is given up. The place is looked for once and has to outlive what is put there; two portals to one place stand in the order in which they
   were made. On a server it writes nothing. **Dialog** (there, `dialog.ts`, `browser/tests/dialog.test.tsx` and the common app
   `dialog`): `<dialog modal open={asks.value} onClose={…}>`. Beside `modal`, `open` is the browser's own `showModal()`: above all else, the focus goes
   in, stays in, and comes back when it closes or goes. One that a server wrote open becomes modal when the script has it, and whoever was in one of
   its fields is there still. Another value that is as true as the last leaves an open one alone. Somebody may close it
   (Esc): `onClose` has to tell the state, or it can't be opened again. `modal` and `open` are written on the tag itself: out of a spread `open` is HTML's attribute. `modal` is the bare word: the tag is modal
   whatever value stands beside it. A row that another order moves keeps its open dialog above the page where the browser can move an element
   (`moveBefore`); elsewhere it falls out of the top layer, as such a row loses its focus ([L4](L4-web.md), traps).
5. **Focus:** `ref` to an element (there, `ref.ts` and `browser/tests/ref.test.tsx`: `<input ref={field} />`, then `field.current?.focus()`; written on the
   tag itself, one out of a spread isn't taken). The common app `focus` has it on every way. Focus on the first field that is wrong: step 3.
6. **SVG:** components whose tags stand in another's `<svg>`, on a takeover too (there: `nodes.ts` and the common app `icon`, fresh and takeover).

**Common apps:** `form`, `fields`, `model`, `kinds`, `later`, `portal`, `focus`, `dialog`; `icon` for SVG. A step the runners can't do yet goes into
`common/page/look.js` and `common/run/target.velt` together.

**Budget:** a key in a form of 10 inputs renders only what shows it (`browser/tests/keys.test.tsx`: no other field is written, and one text changes.
What shows a field is what renders: a form that shows `{form.name}` itself beside `model={() => form.name}` renders at each key, rightly, and none of
the components in it does); the script may grow by 1 KB with gzip, and by nothing for a page that has no form.

## `html={trustedHtml(…)}` (for 0.7.0, the web's alone)

**It does not clean.** What a visitor wrote needs a sanitizer first: `trustedHtml` only says that the program's author vouches for the text.

```tsx
<article html={trustedHtml(post.html)} />
```

- **One type, one name.** `trustedHtml(text: string): TrustedHtml` is the only way to make one, so every place that vouches is found by that name. A text
  or a plain object with the same fields doesn't compile, for Velt and for tsc. Velt also looks at what an `any` holds when it runs ("the value is not a
  TrustedHtml"); tsc takes an `any` for everything, and the page refuses it when it runs. What a request's JSON brings is never one.
- **The server** writes the text as it is between the tag's two ends. **The page** sets it as the tag's content. At the takeover what stands in the
  tag is left alone and not compared: a browser mends markup as it reads it. A later render writes only when the text is another one.
- **Whole markup.** What the text opens it must close: a server's page is read as one text, and an open `<table>` or `<div>` takes what follows it in.
- **Scripts.** A `<script>` in such a text doesn't run when a page sets it. In what a server wrote a browser runs it like any other of the page, unless
  the page's policy says no: the page's nonce and policy aren't touched, and no nonce is added. An `onerror="…"` runs in both.
- **Trusted Types.** On a page with `require-trusted-types-for 'script'` a browser takes no text as HTML. The page says so in plain words and names
  what is missing (a default policy of the page's own); it makes no policy itself.
- **Where.** On ordinary tags of HTML. Not on `script`, `style`, `textarea`, `title`, `template`, `noscript`, `iframe`, `select`, nor on a tag without an end
  (`img`, `br`, …): the types have no `html` there, and a tag that gets one all the same is refused when it is written. Not beside children (refused when
  a page's script is built, and when a server writes it; one out of a spread beside children is left out on both halves, a made one or a text, and the children stand), and
  not beside a `model` (a select, the one tag that could hold both, has none; the two lists of tags are compared by the page's tests).
- **A spread.** Out of a spread it is the same rule: what `trustedHtml` made is HTML; another object, as a request's JSON may bring
  one, is left out and the page stands (a server tells its log once, a development build of the page says why); and a text is an attribute like any other, escaped, which means nothing to a browser.
- **A `<pre>`.** A line feed at the start of the text stays on both halves (the server doubles it, as a browser drops the first).
- **Bytes.** A page without `html` and without a spread has the same script as before, byte for byte in size (the runner's check: nothing of
  `trusted.ts`). A page with a spread pays 123 bytes (45 with gzip) for looking whether its spread has one.

The places: `packages/web-html/src/trusted.velt` (the type), `packages/web-ssr/src/raw.velt` and `out.velt` (`attribute`, `finish`),
`packages/web/browser/trusted.ts`, `transform.mjs` (kind 16) and `style.ts` (a spread). Tests: `packages/web-ssr/tests/trusted.test.velt`,
`packages/web/browser/tests/trusted.test.tsx` and `trusted.dev.tsx`, the common apps `raw` and `rawlate` (in a place that waits for late data:
what came late with a server's page is taken over as it stands).

## Traps

- Somebody types "1." into a number: the number is 1, and what they typed must stay.
- An input method writes in steps: between `compositionstart` and `compositionend` the field isn't the program's to change.
- Setting `value` moves the cursor to the end: only set it when it differs.
- A select's options may come later than its value.
- A browser fills in what it remembers without a key being pressed, sometimes before the script is there.
