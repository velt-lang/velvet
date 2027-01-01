# What only reading finds

Step 5 of [L6](L6-web-html.md). A type refuses what is wrong in one tag. Whether a page can be read aloud depends on what stands in and beside a tag, and on what a
render gave: that is found by looking at the page, in development builds, by `velvet/web` (L4). This is the list, with the reason for each.

## How it is to behave

- **In development builds alone.** A released script has nothing of it: not the checks, not their texts (`common/budgets.txt`, `page script KB`). The check stands behind
  an import of its own that only a development build takes.
- **After a render has settled**, over the elements that it made or changed, never over the whole page at each change.
- **At rest** is when what names another element or counts the whole page is looked at (cases 4, 5, 6, 16, 17): after the render, and not before the server's answer
  has ended (`DOMContentLoaded`). A page with late parts is whole only then: until then an `id` that a late part brings isn't missing.
- **What nobody reads is left out:** what stands in a `<template>`, has `hidden`, or is in something `inert` or `aria-hidden="true"`. By the attributes alone, never by
  the computed style: a style sheet may change, and asking costs a layout.
- **One line for each element and kind, once:** `console.warn` with the element's opening tag as it is on the page (after a spread and a render: the page has the
  element, not the source), the component's name once the page knows it and until then where the element stands, what is missing and how to mend it. Nothing is
  thrown, nothing is changed on the page.
- **No way to silence one line.** What is right has a way to say so in HTML itself (`alt=""`, `aria-hidden="true"`, `role="presentation"`), and the list below counts those.
- **Two kinds:** *wrong* can't be right, whatever the page is for. *Asked* may be right: the line says what to check, and stays out once the element says which it is.
- **A server's file is read too**, since the page takes over what the server wrote: the same check runs at the takeover.

## The list

"Name" below is what a screen reader says for an element: its text, or the `alt` of an image in it, or `aria-label`, or the text of what `aria-labelledby` names, or
its `<label>`; last of all `title`. (https://www.w3.org/TR/accname-1.2/)

| # | What | Kind | Found by | The reason |
|---|---|---|---|---|
| 1 | an image without `alt`: `img`, `area`, `input type="image"` | wrong | the attribute is absent (`alt=""` is right: decoration) | without it the file's name is read, letter by letter. WCAG 1.1.1 |
| 2 | a button or a link without a name: `button`, `a[href]`, `summary`, and what has their roles | wrong | no name by the rule above; an icon alone is the usual case | "button" is all that is said, and voice control can't name it. WCAG 4.1.2, 2.4.4 |
| 3 | a field without a name: `input` (but `hidden`, `submit`, `reset`, `button`, `image`), `select`, `textarea`, `meter`, `progress`, `output` | wrong | no `<label>` around it or for its `id`, no `aria-label`, no `aria-labelledby`; a `placeholder` doesn't count | "edit text" is all that is said, and the placeholder is gone at the first letter. WCAG 1.3.1, 3.3.2 |
| 4 | a label that is nobody's | wrong | `for` names an `id` that isn't on the page, or there is no `for` and no field in it | a press on it goes nowhere, and the field it was meant for has no name |
| 5 | a name of another element that isn't there: `aria-labelledby`, `aria-describedby`, `aria-controls`, `aria-owns`, `aria-activedescendant`, `aria-errormessage`, `aria-details`, `list`, `popovertarget`, `commandfor`, `headers`, `form` | wrong | each word is looked up as an `id`, when the page is at rest | the name, the description or the link is silently missing |
| 6 | an `id` twice | wrong | a table of the document's `id`s, the shell's too (an app's may meet one of the shell); those inside a `<template>` don't count | whatever names it finds the first, which may be the wrong one; a label then names another field |
| 7 | a press on what a keyboard can't reach: `onClick` (or `onPointerDown`, `onMouseDown`) on a tag that is no button, link or field, without a `role` and a `tabindex` | wrong | the handler and the tag; a handler on a `form`, `main`, `ul` … for the presses in it is the same thing, so: only where nothing in it can be focused | who has no mouse can't do it. Mended by a `<button>`, which also gets Enter and Space. WCAG 2.1.1 |
| 8 | a role without its keys: `role="button"`, `"link"`, `"checkbox"`, `"tab"`, `"menuitem"`, `"option"`, `"switch"`, `"slider"` … with `onClick` and without `onKeyDown` or `onKeyUp` | asked | the role and the handlers | the role promises Enter or Space, and only a `<button>` has them by itself |
| 9 | a role without what it must say: `checkbox`, `switch`, `radio`, `menuitemcheckbox`, `menuitemradio` without `aria-checked`; `slider`, `scrollbar` without `aria-valuenow`; `combobox` without `aria-expanded`; `heading` without `aria-level` | wrong | the role and the attributes (ARIA 1.2, "required states") | it is read as a checkbox that is neither ticked nor not |
| 10 | hidden from a reader and still reached: `aria-hidden="true"` on what can be focused, or around it | wrong | the attribute and what can be focused in it | focus lands on something that says nothing. WCAG 4.1.2 |
| 11 | a `tabindex` above 0 | asked | the number | it comes before everything else on the page, for everybody, in every component that is shown later. WCAG 2.4.3 |
| 12 | a dialog without a name: `dialog`, `role="dialog"`, `role="alertdialog"` | wrong | no `aria-label`, no `aria-labelledby` | it opens with "dialog" and nothing of what it asks |
| 13 | a frame without a `title`: `iframe` | wrong | the attribute | its address is read |
| 14 | a picture in SVG that says nothing: `svg` that stands alone in a button or a link, without `role="img"` and a name and without `aria-hidden="true"` | asked | where it stands (case 2 finds the button; this one says which of the two to write) | an icon is either the button's name or decoration, and has to say which |
| 15 | a page without its language: `html` without `lang` | wrong | a server's page, once | the words are read with the wrong voice. WCAG 3.1.1 |
| 16 | headings that skip: an `h3` after an `h1`, or no `h1` | asked | the page's headings in their order, at rest | headings are how a page is walked through; a gap reads as a part that is missing |
| 17 | a group of fields without a name: `fieldset` without `legend`, radio buttons of one `name` outside a `fieldset` or a `role="radiogroup"` with a name | asked | the fields and what is around them | "yes, radio button, 1 of 2" doesn't say what the question was. WCAG 1.3.1 |
| 18 | a film without text: `video` without a `track` of `kind="captions"` or `"subtitles"` | asked | the tags in it | who doesn't hear it has nothing. WCAG 1.2.2. (One without speech is right as it is: then it says `aria-label` and the line stays out) |
| 19 | what moves the reader away: `autofocus` anywhere but in a dialog | asked | the attribute and where it stands | a screen reader begins there and never hears what came before |

Not on the list, because a type refuses it already (steps 1 to 3): a role that isn't one, a word that an `aria-…` hasn't, a truth of ARIA written as a bare name, an
attribute of another tag. Not on it either: colours and sizes, which a style sheet has and no tag.

## In which order to build it

1 to 6 first: they are certain, they are what a form and a list of pictures get wrong, and 3 to 6 share one table of `id`s. Then 7, 9, 10, 12, 13, 15. The asked ones
last, each with the way to say "this is right" in the line itself.

## How others do it

- **Svelte** warns while it compiles, each with a code, and a comment in the source silences one: https://svelte.dev/docs/svelte/compiler-warnings (`a11y_missing_attribute`,
  `a11y_click_events_have_key_events`, `a11y_label_has_associated_control` …). We take the kinds; we look at the page and not at the source, since what a component is
  given, and what a spread has, is only known when it runs; and we have no comment that silences.
- **eslint-plugin-jsx-a11y** is a linter's rules over JSX: https://github.com/jsx-eslint/eslint-plugin-jsx-a11y#supported-rules. The same kinds again; it can't see through a
  component either, which is why its `label-has-associated-control` needs to be told which components are fields.
- **axe-core** looks at the page as it is: https://dequeuniversity.com/rules/axe/. It is the fullest list and sorts each finding by how sure it is ("needs review"): that is
  our *asked*. It runs when one calls it, over all of the page; we run after a render, over what changed, and keep to what a render can get wrong.
- **React** warns in development builds about what it can tell itself (an unknown attribute, a `value` without a handler) and leaves reading to the two above:
  https://react.dev/reference/react-dom/components/common. We put both in one place, since the page already knows each element that it made.
- The rules themselves are the standards': https://www.w3.org/TR/WCAG22/, https://www.w3.org/TR/wai-aria-1.2/ (which states a role must have), https://www.w3.org/TR/html-aria/
  (which role a tag may take), https://www.w3.org/WAI/ARIA/apg/ (which keys a role promises).
