# The framework: one core, many targets

An app is written once in components. What shows them is a target: a window (`velvet/native`), a page of a browser (`velvet/web`), a server's HTML
(`velvet/web/ssr`), later a terminal. The model is SignalX's (https://github.com/signalxjs/core): a setup that runs once gives a render function that
runs again when something it read has changed.

```tsx
const Row = component<{ book: Book } & Define.Slot<"default">>(({ props, slots, signal, onUnmounted }) => {
  const likes = signal(props.book.likes);          // once for each place it stands in
  return () => (                                    // again when something it read has changed; on a server once
    <li>
      {props.book.title} <button onClick={() => { likes.value += 1; }}>{likes.value}</button>
      {slots.default?.()}
    </li>
  );
});
```

| Folder | Package | What | Page |
|---|---|---|---|
| `packages/reactive` | `velvet/reactive` | signals, computed values, effects, objects changed in place | [L2](L2-reactive.md) |
| `packages/core` | `velvet/core` | component, props, slots, models, stores, data; no tag, no screen | [L1](L1-core.md) |
| `packages/web-ssr` | `velvet/web/ssr` | HTML from a server | [L3](L3-web-ssr.md) |
| `packages/web` | `velvet/web` | a page: takeover, lists, events, inputs | [L4](L4-web.md), [L5](L5-web-inputs.md) |
| `packages/web-html` | `velvet/web/html` | HTML's tags as types, and the `Html` both write to; not published | [L6](L6-web-html.md) |
| `apps/shop` | | the web shop | [L10](L10-shop.md) |
| `apps/` | | the example in a window, and a component package without tags | [L11](L11-native-example.md) |
| `common`, tests | | safety and speed | [L12](L12-safety-speed.md) |
| `packages/router` | `velvet/router` | pages by their address, layouts, links | [L15](L15-router.md) |
| `packages/rpc`, `packages/session` | `velvet/rpc`, `velvet/session` | functions of a server, called from any target; who is signed in | [L16](L16-rpc.md) |
| `apps/shelf`, `apps/shelf-window` | | forms, and a small whole app over a database, as a page and as a window | [L17](L17-forms-example.md) |

## Which import for what

| Import | For | Its context has |
|---|---|---|
| `velvet/core` | every target; no tags | props, slots, signals, stores, data |
| `velvet/web` | **a page and a server: the usual one of a web app** | the same, and HTML's tags |
| `velvet/web/page` | a page alone | and `root` |
| `velvet/web/ssr` | a server alone | and `request`, `response`, `gone`; `pageResponse`, `pageText` |

A component of `velvet/web` stands in one of the other two; the other way round is a type error, and so is `root` or `request` in a file for both. So is a tag of
another target. **`Child` is one type everywhere,** the core's, as a slot gives it: a value that another target's JSX made is refused when it is shown, by an error
that names it and both targets.

`velvet/web` has two halves, and the program's target says which it is (`imports` in `packages/web/package.velt`): `src/both.velt` where the condition `browser` holds,
else `src/server.velt`. Never `js`: a script on a server has that too. **The compiler we are pinned to sets `browser` for no build yet.** Until it does, a program that
is built by Velt gets the server's half, which is right for every such program; the page's script is made by `common/page/bundle.mjs`, which names the page's half itself,
in TypeScript. The page's half in Velt's words is compared with the other's signatures by `velt check`, and runs nowhere. Checked by itself, `packages/web` warns
that `browser` is never chosen: that warning goes with the pin.

## Setting up

A clone of what the framework needs takes seconds. (`apps/shop` has to be among it: velt wants a member for every line of the workspace.)

```sh
git clone --filter=blob:none --sparse --single-branch --branch <branch> https://github.com/velt-lang/velvet && cd velvet
git sparse-checkout set packages/{reactive,core,web,web-ssr,web-html,web-router,router,rpc,session} apps/shop common scripts docs
git config core.hooksPath scripts/hooks
velt install && git update-index --assume-unchanged velt.lock.json
```

`velt install` rewrites `velt.lock.json` to the packages that are there: the last line keeps that out of commits. Whoever adds a package or a dependency
makes the lock file in a whole checkout. `packages/native` needs a whole checkout, Rust and a Vulkan driver (`mesa-vulkan-drivers` draws without a card).

**The compiler first, in the background:** `scripts/framework-toolchain.sh` builds the Velt that these packages need, at the commit that stands in it, and links it beside the one called `velvet`, in some ten minutes on four cores; it does nothing where
the right one is there. `scripts/env.sh` takes it as soon as it is ready. Until then what needs no JSX of its own can be checked with `velvet` (the repository's README.md says how that is built); the tests of `web-ssr` don't build there.

**Velt's own packages** of the same commit lie beside that compiler, fetched by the same script where they are missing: `velt/net/http/server` is in no registry before Velt 0.7.0.
`$VELT_PACKAGES` is their folder, for the programs of the common apps, which name one in their `program.json` (`"velt": { "velt/net/http/server": "http-server" }`).
**An app names the server in its own `package.velt`, by git at the pinned commit**, until Velt 0.7.0:
`"velt/net/http/server": { git: "https://github.com/velt-lang/velt", rev: "<the commit in scripts/framework-toolchain.sh>", path: "packages/http-server" }`. Not by a version
with a path in `apps/package.local.velt`: that holds under `apps/` alone, and every command elsewhere in the workspace then fails for want of the package.

## Checking

| | |
|---|---|
| `scripts/quick.sh core web …` | one package's types, its tests and the common apps on its target; well under two minutes |
| `APPS="rows late" MODES=fresh scripts/quick.sh web` | some apps, one way |
| `scripts/framework.sh [--breaks] [--budgets]` | everything in one run |
| `scripts/budgets.sh server workers` | what it costs, and what more workers bring, against `common/budgets.txt` |
| `scripts/web/engines.sh firefox webkit` | the same pages in other engines; [browsers.md](browsers.md) says what works where |
| [native-cost.md](native-cost.md) | what a window pays for the shared core, and what to count after a change of `core`, `reactive` or `native` |
| `scripts/mutate.sh packages/core` | that the tests can fail |

A browser is found by its name, or named in `$BROWSER`. Nothing uses the network but the first run, which fetches esbuild and typescript by the hashes in
`common/page/package-lock.json`.

**The common apps** (`common/README.md`) are the specification: small apps, and after each step the whole tree and what the app said. A page and today's
window were written apart and agree on them. A lane is done when they are green on its target, its own tests are green, it is within budget, and somebody
who didn't write it has read it. `common/targets.txt` says in one line what a target runs on: when your package can take over, that line is yours to change.

**`common/whole` is temporary:** the small server that was there before `packages/web-ssr`. It goes when nobody compares with it any more. (Its page has become
`packages/web/browser`.)

## What holds for every target

1. **When.** Effects and renders run after the code that is running has ended, once, parents first; in a component its effects before its render. The
   target's clock says when: a page a microtask, a window its next frame, a terminal the end of the key. A computed value is right whenever it is read.
   Effects side by side run in the order in which they read what changed. One that changes what it reads without end is stopped alone, as an error of the
   flush, and runs again when something it reads changes. All of it holds for `effect` of `velvet/reactive` and `velvet/native` as well: there is one kind.
2. **At the start:** setup (an effect runs at once in it), created, render, then the components in it; mounted when all is in place, in the order of the calls.
3. **At a change:** the component's effects, its render (components that are new in it are made then), `updated`, then the components in it that were there.
4. **At the end:** what goes ends before what comes begins. Children before parents, those side by side the last first. In each, its effects' cleanups, then
   what `onUnmounted` was given, the last first. What it shows still stands there.
   All of it is over before the `updated` of the component whose render dropped it. In which order rows end that go in one render is no promise.
   (A router makes the new page while the old one stands: at the change the old one ends, then the new one takes its place, then it is mounted. A page given up
   before it was shown ends as any other, with its cleanups and `onUnmounted`, and its loads are aborted; only `onMounted` never runs for it.)
5. **An error** in a setup, a render, a computed value, an effect, a hook or a handler, also after an `await`, goes to the nearest `errorScope`. What failed is
   left out whole; `retry` makes it anew.
6. **A change made in place is shown.** How many renders that takes is no promise. An object of a class is held as it is.
7. **A store belongs to the app, on a server to the request,** not to who asked first, and sees nothing that a component provides.
8. **No variable of a module** in `reactive`'s cells, `core`, `web-html` and `web-ssr`: on a server it would put all requests under one lock.
9. **Requests leave nothing.** Whoever makes a `Last` ends it, on every way out.

## Rules

- The types are frozen (`common/types` holds what they promise). A change is agreed with every lane first.
- One lane, one folder. What is missing elsewhere is asked for, not written there.
- The test comes first; break the code, see it fail, and add the break to the package's `mutations.txt`.
- Files under 400 lines, one concern each. A new package gets its row in `docs/layers.md` in the same commit. The rest: `CLAUDE.md`.
- Nothing is copied from SignalX or another library without naming its licence. Names and behaviour may be the same.

## Gaps in Velt met so far

| What | The way round |
|---|---|
| `cx.signal<Item[]>([])` on a getter that gives a generic function loses its type argument | take it out first: `({ signal }) => signal<Item[]>([])` |
| an `async` method can't be called in a closure that is given to another method of the same object | a plain method that returns the promise |
| a list written out isn't taken for a type that has `undefined` and lists of itself | name the inner list: `const inner: Child[] = […]` |
| a generic method can't be taken out of an object | a getter that gives a generic arrow function |
| `JSON.stringify` of a `T \| undefined` | keep the value in a list of none or one |
| `const slots = { row: … }` can't be a tag's slots: an object made with less can't be spread as one that may have more | write it in the tag, or `const slots: Slots<P> = { row: … }` |
| a type parameter's constraint isn't enough to make an empty object of it (`{} as S`) | through an `any`, once: `made` in `packages/core/src/slots.velt` |
| a handler written apart for less than the tag gives it, `const over = (e: UiEvent): void => …` on `<input onBlur={over}>`, is refused as a JSX attribute (as an argument it is taken); and a `UiEvent<UiInput>` is no `UiEvent<UiElement>`: an interface with methods isn't the same interface of a wider parameter (velt #8405) | give the handler the element as a parameter, `function over<T>(e: UiEvent<T>)`, and call it in the tag: `onBlur={(e) => over(e)}` (`common/types/both/events.tsx`) |
| an attribute with a `-` in its name is taken as it is, also when the tag's type names it: `<div aria-live="loud">` and `<path stroke-linecap="rund">` compile, and `tsc` refuses both (mended by velt #8377, after the compiler we are pinned to; then two refused programs go into `common/types/wrong`) | none in Velt: `tsc` finds them in a file that both read (`common/types/both`); `role`, without a `-`, is checked by both |
| a field assigned by its name through an `any` (`x.model = …`), or an `any` spread (`{ ...x }`), anywhere in a program, also where nothing calls it: nobody in it may hand on an object as one of a type with more, and the program has code for every type that the `any` could be, also those of components it doesn't use (350 KB in a window's app) | go through `Object.keys`, and set by a name that is only known then, as `propsOf` does. `scripts/app-needs.sh` looks whether one has come in |
