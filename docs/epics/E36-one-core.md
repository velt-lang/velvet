# E36: one core, many targets (the native side)

**Goal:** one framework. A small shared core has the components: signals, setup, props, slots, models, provided values, life, error scopes. A target is a package
of its own over it: native windows (Velvet as it is), the web (HTML from a server, and the page that takes it over), a terminal. A component is written one way:
`component(({ props, signal, slots }) => () => <JSX />)`. A server's program never fetches the packages of the native target.

**Status:** a plan. Nothing is moved. What is called **tried** below was built in trees that are not merged; the web's side (names and types of the core in full, a
server's state, its steps) is written by its own lane.

**Names**, as `docs/layers.md` has them: `velvet/reactive`; `velvet/core`, the shared core, new; `velvet/native`, which was `velvet-core` and is what an app of windows imports;
`velvet/web` for a page, `velvet/web/server` for its HTML, `velvet/web/html` for the types of the tags of both (packages of their own: the server never depends on `velvet/web`); `velvet/terminal`. Below, **core** is the shared one and **native** is `packages/native`.

## 1. Where it is cut

Tried (branch `core/cut-trial`, not to be merged): these files in a package of their own that needs `velvet/reactive` alone, 1,540 lines, with native over it. No app and no other package was changed. All
1,031 tests of `packages/native` pass, and those of `kit`, `tune`, `a11y`, `canvas3d`, `code` and `heapcount`; of `devtools` one couldn't be tried, as it opens a window.

| File today | Lines | What ties it to native | How that is cut |
|---|---:|---|---|
| `hook`, `inject`, `life`, `model`, `mount`, `props` | 640 | nothing: they need `velvet/reactive` and each other | moved whole |
| `component` | 150 | `Child`, `Children`, `Element` | moved whole, as those types move |
| `slots` | 46 | `nodes.hold` and `letGo` | moved whole, as the table moves |
| `errors` | 78 | JSX, but only a fragment and a component | moved whole; it is compiled with the core's own JSX |
| `node` | 249 | the values on a tag: styles, refs, handlers | moved; a node's `values` are the target's, and the core can't read them (`any`) |
| `jsx-runtime` | 281 | tags, styles, events | `Element`, `Child`, `Children`, `Fragment`, `jsxComponent` move; the tags, `AttrValue` and `jsx` stay |
| `ref` | 139 | `UiElement` and its box | `Ref`, `ref`, `Told`, `refer` move; `UiElement` and `Box` stay |
| `same-child` | 128 | compares styles, layers, attributes | comparing children and nodes moves; comparing two tags is asked of the target |
| `render` | 812 | elements, layout | `Instance`, one use of a component, moves (170 lines); the renderer stays |

`data` (`useData`) can follow as it is: it needs only the type of an element. `action` can too, once its overload for `background`, which needs threads, is native's.
Styles, events, layout, elements, text, focus, scrolling, motion, layers, windows, menus, `persist`, `background` and custom tags stay.

**Two doors.** What every target needs lies in `packages/core/src`: components, their context, slots, models, provided values, error scopes, loads. What only a target needs that *keeps* what it shows lies in
`packages/core/src/stays`: the table of nodes, `Instance`, `Props`, the comparing. A server imports only the first, so it gets no variable of a module and no proxy; native imports both, and so may a terminal.

**`Out` and `Host` are two sides of that.** `Out` is what a component writes to and gets its context from: every target has a class of its own, one object for each window or request. `Host` is what the second door asks of the target
behind it: there is one, an app never sees it, and a server has none. Native's `Out` puts what it is given into the table, and `Host` brings what is in the table onto the screen:

```ts
abstract class Host {
  abstract bring(view: View, at: i32, out: Child): void;   // place `at` shows `out` now
  abstract draw(at: i32): void;                            // runs the render of the component at `at`, if one is still there
  abstract fail(error: Error): void;                       // for the errorScope around what is being brought up to date
  abstract sameMarks(x: i32, y: i32, held: bool): bool;    // do two tags say the same?
  abstract get held(): bool;                               // some tag has a style that is changed in place
}
```

`Definition`, `Props` and `Inside` stay as they are, behind the second door. Native's files that had them hand on the core's names, so nothing that imports them changes.

### What an element is

Each target has an `Element` of its own, so that `<view><div /></view>` doesn't compile. **The JSX import source of a file says which tags it has and which `Element`**: a file with native tags is compiled for
native, a component package without tags once, against the core.

- What can be shown is, in the core, a `Part`, an abstract class; a `Made`, what a component of the core gives, is one, and so is the web's own class. A target's tags take its own elements and `Made`.
- Native's elements stay rows of a table: as objects they would cost an allocation for each tag. So the core knows a second kind, a struct that says where in its target's table it lies:

  ```ts
  export struct Placed { readonly id: i32; readonly turn: i32; readonly held: Held | null }
  export type Here = Placed | string | i64 | f64 | boolean | null | undefined;     // what native's JSX gives, as today
  export type Child = Part | Part[] | Child[] | Here | Here[];                     // what the core's props and slots take
  ```

- A component of native says so in its type: `(props, out: NativeOut) => Element`. Without the second parameter it would pass for a component of any other target, as a function may have fewer parameters than it is given.
  Native's `component` does that; no app sees it.
- Native's `jsxComponent` gets all kinds, its own, the core's and plain functions, and puts a `Made` into a row, so native's own type doesn't grow.
- A component without tags writes to the `Out` it is given: a text, a child, a key, a component. Native's `Out` is a builder over the table. `Instance` asks its definition once which of the two it is; components with
  native tags never go that way.

Tried together, with types and with small programs: tags of two targets in each other are refused, as is a component of one in another; a component of the core takes native's elements as children, from slot functions, and as what
a `map` gives. **One limit:** a mix through a slot of a core component passes the types, a native list of the core with a `<div>` in its row. The target meets a `Part` that isn't its own and throws, naming both. With the target
as a type parameter this is refused as well, but only a function can have one, not `const List = component<…>(…)`.

## 2. State

One drawing thread has, as variables of modules: the graph and what it follows (`velvet/reactive`), the table of nodes, whose setup runs (`life`, `render`), the values of last resort
(`inject`) and the loads under way (`data`). For windows that is right: one thread draws all of them, an app shares signals between two windows, and a call away is as near as can be. On
a server a variable of a module is what all requests wait for, so the core may have none that a server reaches.

**So not the state is handed in, but the functions over it.** Setup gets `signal`, `computed`, `effect`, `onMounted` and the others from its context, and the target makes that context:

- *Native and the page* hand over today's functions, over the one graph of their thread. The imported `signal()`, `effect()` and `onMounted()` go on working there, so no app changes.
- *A server* hands over others: a signal is a plain field, `effect` and `onMounted` do nothing. It runs setup and render once, into text, and needs neither graph nor table nor views.
- Velt can choose a generic function while the program runs and keep its type: `signal: once ? plain : live`, typed `typeof live` (tried).
- A component for every target takes all of it from its context. The import of `signal` is for apps of native and of the page.
- `props` and `slots` are proxies in native, made by the target too: a server gives the objects themselves, and has no proxy in its program. In a target that stays, a slot must be read late: a parent gives new functions with
  each render, and one that wasn't there at first may come.
- A value of last resort belongs to a `Last`, never to a module: native has one for all windows, a server makes one for each request. So do the loads of `useData`, by their key. What leans on it today: defaults (`useTint`, `useLabelled`, `useTitled`, the kit's
  skin and locale, a field's error), and state that two windows share (`useToaster`, the kit's `useShown`, the tooltips' group).
  Such a value is made under an owner of its own, not under the component that asks first, and is given no window and no request.
  The groups of tabs, radios and the like throw without a parent, everywhere.

### What it costs native

10,000 rows, each with two texts, made and ended, all rendered again, one signal changed; no layout and no picture, so nothing hides what the core does. On Linux, against `1fb58f6a`. The clock
varied by 10 % between runs of the same program and shows no difference between any two of them, so instructions are counted, as an app is shipped.

| Trial | Taken from memory | Rows as components | Rows as plain tags |
|---|---|---:|---:|
| **The whole cut**, as in section 1 | the same | +1.4 % | +2.2 % |
| the same, reading a node's values by a function that takes null too | the same | +1.6 % | +3.1 % |
| the values as `any` alone, nothing moved | the same | +0.9 % | +2.3 % |
| instead, names and values in a table of native's own, told when a node ends | the same | +1.2 % | +2.6 % |
| `Signal` knows whether anyone may follow it | the same; 8 bytes more a signal | -0.2 % | +0.2 % |
| instead, each signal has its graph handed in | the same; 8 bytes more a signal | +0.7 % | +0.5 % |
| the same, 100,000 signals made and read in an effect 20 times | | +7.6 %; the flag: +0.2 % | |

A new member in the union `Element` costs rows as components 1.4 % and plain ones 2.1 %, and one more allocation for each component (counted in a quick build): hence the row for a `Made`.

The graph as an object in each signal also makes a ring: graph, effect, what the effect captures, signal, graph. It lasts until every
scope in it has been ended. That is one more reason to hand over functions. A `Last` has the same, so whoever makes one ends it, a server on every way out of a request.

The gate for each step: the same allocations, and at most 3 % more instructions **in sum**, over all steps. The cut takes 2.2 of them on plain tags, most of it, as far as a profile shows, for reading a node's values, whose type is
asked for each time; how that is written made a third of the 3.1, so each step is counted as an app is shipped, not in a quick build (which said 1.1 where the shipped one said 3.1).

## 3. `onMounted` and the order of things

Nothing changes in native; this is what the core promises for every target that stays.

- `onCreated` after the setup, before the first render. `onMounted` once, **in the order of the calls**, so parents first: in native after the first layout and before the picture shows, so that a `ref` has its box.
  The core only knows that somebody collects them (`Mounts`, which the target provides); *when* they run is the target's. A server collects none.
- `onUpdated` after each render but the first, right after the component's own elements are changed. Children that are new in that render are there by then; those that render again do so after it. `onUnmounted`: children first, then the component's own, the last registered first.
- What throws in a setup, a render, an effect, a hook or a handler, also after an `await`, goes to the nearest `errorScope`; what a component throws in its own setup goes to the one around it.
- In a setup an effect runs at once, so before the first render. After a change: effects first, then renders from the outside in, once; when that is, is the target's: native does it before the next event or picture.
- `effect` in the context hands its function an `onCleanup`, as the imported one belongs to whatever runs now, which only one thread can say. A function without parameters goes on fitting.
- `useData`: another key shows `pending` and no value, `refresh()` shows `refreshing` with the old one. A new function in an `on…` prop is no reason to render, and the newest is called.
- A change in place, `state.user.name = "x"`, is shown. How many renders that takes is not promised: native compares objects, a page may follow each field.

## 4. What others do, where it touches native

- **SignalX** has the same cut: `runtime-core` makes a renderer from a table of functions over the target's nodes, and its targets are packages beside it. We take the cut, the context and the names, but
  no table of functions for each node: native's renderer knows its elements, and `Host` is asked once for each render of a component. [runtime-core](https://github.com/signalxjs/core/tree/main/packages/runtime-core/src)
- **Vue** makes renderers the same way, `createRenderer` with functions for a target's nodes, and types them by the node. Its current component is a variable of a module, which is safe where one thread does one
  thing at a time, but not on a server of many threads. [Custom renderer API](https://vuejs.org/api/custom-renderer.html)
- **Solid** compiles JSX for a target, chosen in the build, and has a universal renderer for all others. We choose for each file, by its JSX import source, so one program may have two targets.
  [solid-js/universal](https://github.com/solidjs/solid/tree/main/packages/solid/universal)
- **React** keeps its core, the reconciler, apart from hosts (DOM, native), and `react` itself has almost nothing in it: hooks are handed on to whoever renders. We take that a component package needs the small core only.
  [react-reconciler](https://github.com/facebook/react/tree/main/packages/react-reconciler)
- **.NET MAUI** builds one project for each system, chosen when building, with files that only one of them has; an analyzer refuses a system's API where another may run.
  We have both, stricter, by the conditions of `package.velt` (below). [Single project](https://learn.microsoft.com/dotnet/maui/fundamentals/single-project),
  [platform compatibility analyzer](https://learn.microsoft.com/dotnet/standard/analyzers/platform-compat-analyzer)
- **Blazor** shares a library of components between the web and a native app, which shows them in a web view; a component that asks for a way of rendering which the native app lacks fails when it runs. We share
  what has no tags, let each target draw it with its own elements, and want such a mistake found when compiling.
  [Blazor Web App and MAUI](https://learn.microsoft.com/aspnet/core/blazor/hybrid/tutorials/maui-blazor-web-app)

### One component library for the web and native

A package without tags needs the core alone. Tried with the cut: one like this, compiled against the core, shows native's texts in a stage. It holds the state, the life and the structure, and takes what is seen as slots; each app, or a small package for each target, gives those with its own tags:

```tsx
// shared, compiled against the core: no tag in it
export const Basket = component<{ items: Item[] } & Define.Slot<"row", Item>>(({ props, slots }) => () => <>{props.items.map((i) => slots.row?.(i))}</>);
// native                                                         // web
<Basket items={all} slots={{ row: (i) => <text>{i.name}</text> }} />   <Basket items={all} slots={{ row: (i) => <li>{i.name}</li> }} />
```

A library that shall have a look of its own on both, such as the kit, has a part of each kind: the shared package and one with tags for each target, chosen by which one the app imports. A set of tags that both understand is a
later question.

### A file for one system only

What only one system has (its own way to recognise a face, say) is a file under a condition in the app's `package.velt`, as `#native` is in our packages today:

```ts
imports: { "#face": { darwin: "./src/face-darwin.velt" }, "#share": { darwin: "./src/share-darwin.velt", default: "./src/share-none.velt" } }
```

Tried: importing `#face` in a build for Linux **is a compile error** that names the systems it has; the file's types are its own exports. Where there is a `default`, `velt check` compares the files on whichever system it runs, and
refuses a name that only one of them exports. So an app either gives the others an answer (`default`), or can't be built for them. The conditions are those of Velt: `darwin`, `linux`, `win32`, `js` and the like. There is none for a phone yet: that
belongs to [E24](E24-phones.md).

## 5. The steps

Each goes into a round by itself, leaves every app running with its code unchanged, and is one branch of one lane. For each: `scripts/check.sh`, all tests of `packages/native`, `kit`,
`tune`, `devtools` and `heapcount`, the window tests on the three systems, the golden pictures unchanged, and the bench below within the gate.

0. **The bench.** `packages/heapcount/bench/rows.velt` (in this branch) builds one program; `rows plain` and `rows parts` (and `frame` behind either, with the layout) print the clock and the allocations. For instructions:
   `valgrind --tool=callgrind --callgrind-out-file=/dev/null <program> parts` on Linux, before and after; two runs differ by less than 0.01 %. *Write down the figures of the commit you start from.*
1. **Cut in place**, still in `packages/native`. `node.velt`: `values` become `any`. `ref.velt`, `same-child.velt` and `jsx-runtime.velt` are split in two each, by the table in section 1. `Instance` goes out of `render.velt`
   into a file of its own over `Host`. `event.velt` imports `Place` as a type only (section 6). After this step the files of the second door import nothing of native's but each other.
2. **The package.** Those files move to `packages/core/src/stays`; native's old files hand on the names. The hook for components that are made anew after a save stays with them (`watch`, `setups`: a null check each); the work it does stays with
   whatever has a window. `scripts/layers.pl` knows the package, and is broken once to see it fail. Tested by: a program that imports the core alone, with one component, compiles, and its packages are the core and `velvet/reactive`.
3. **The target makes the context.** The context becomes a struct with getters, made by the target; `props` and `slots` are given by it too. `Part`, `Made`, `Out` and `Placed`; native's `Out`, and its row for a `Made`.
   The compiler has to call a component with an `Out` from native's JSX as well, whose elements are values: this step waits for that, the ones before don't.
   Tested by: one component package without tags, shown in a stage and by a small target in the tests that writes text and keeps nothing; a file that must not compile for each wrong mix.
4. **`Last`.** Values of last resort and the loads of `useData` go there; `useData` and then `useAction` move. Tested by: two windows share a toaster; two runs of the text target share nothing.
5. **Proof with another target**: the terminal, small, over the core alone, with the package of step 3. The web's lanes go on from step 2 with their own steps.

**For 0.7.0 at least:** steps 0 to 4, and one example of a component package shown in a window and in a page. The terminal is a proof and may stay an example.

**What of our apps must change: nothing.** They import `velvet/native`, which hands on the same names. Eleven places in other packages import a file of `packages/native` by its path (`jsx-runtime`, `swap`): both files stay. A package of
components that is to work on the web as well takes `signal` and the rest from its context, and has no tags.

## 6. What we don't know

- **The order of modules.** Native's files import each other in rings, so a new import can turn round who is loaded first, and a constant is then read before it is made. The cut did that once: a test file ended before it began, as
  `input.velt` makes a `UiEvent` when it is loaded. An `import type` in `event.velt` takes it out of its ring, and that file passes. There may be more on other systems: only a run of all tests says so.
- **The other systems.** All figures are from Linux. Those of macOS and Windows, and a whole app with layout and pictures, are step 1's to count.
- **The context as a struct**: fewer allocations are expected, as today's is an object of ten fields for each component. Not measured.
- **Two targets in one program**: the types allow it. That both at once work, a window and a server with one core, is not tried; a server's context touches nothing of the graph, so nothing is known against it.
- **Tools.** Whether `velvet/tune`, which wraps JSX to mark it, and the dev tools need anything of a target but native. Both stay native's for now.
