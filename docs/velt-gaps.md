# Velt gaps

What we met in Velt (main at `15aca88c98`), what we do instead, and where it is filed. Remove a
workaround when its issue is closed and the pinned compiler has the fix.
All of it, in order of weight and with what is no gap, is in the tracking issue velt #5676, kept by the integrator.

| Gap | What we do | Filed |
|---|---|---|
| `velt fmt` changes what a program does: in `return (`, a comment on a line of its own and then a JSX tag, it takes the parentheses away and leaves `return // the comment` with the tag on the next line, so nothing is returned. No error, and `velt check` says nothing. With a number in place of the tag it is right. | The comment stands before the `return`. | velt #6958 |
| `velt lsp` completes nothing after `face.` when a line that uses `face`, such as `console.log(face);`, stands before it; without that line it gives 25 names. | None: an editor shows no suggestions there. | velt #7198 |
| A string compared with itself (`a === b`, one and the same) is read through to its end: 1 to 2 ms for 4 MB. What a component is given is compared so for each picture. | The text of a language's grammar is in an object of a class (`GrammarFile`), which isn't looked into. | velt #7223 |
| `{ ...ROUND, duration: 4.0 }`, given to a function, where `ROUND` is a constant of the module with a `"linear" as const` in it: `velt check` of core's tests takes 154 s of processor time instead of 59, and warns of a `catch` in another file because of "mismatched types" here. A small program doesn't show it. | Write the fields out (core's `unseen.velt`). | not yet |
| A method that names a function with a `spawn` in it, in a class that a component's props lead to: `velt check` of the app then refuses every closure of core, the kit and the app that holds a signal ("this function captures …, and it runs on other threads"), sixty of them, and names none of the lines that did it. The package by itself says nothing. | The function is called through a field of the class, as core's `keeper.velt` and the workbench's `safekeep.velt` do. | not yet: no small program |
| A `Timer` in a field of a class that a component's props lead to: "is read here without its lock", at the component. | A function that takes the timer back in the field, in place of the timer. | velt #7301 |
| JSX passes by the overloads of a function and takes the types of its implementation; a call takes them. | Components of their own: `MultiSelect` and `MultiCombobox` beside `Select` and `Combobox`. | velt #6455 |
| JSX refuses a component whose props are a union; a call takes it. | The same: `MultiSelect`, `MultiCombobox`. | velt #6456 |
| A component whose model is a pair, `Define.Model<[f64, f64]>`, makes every other control of the program take more memory: a checkbox that is drawn again 157 blocks in place of 129, a switch 374 in place of 317. | A struct: `SliderRange` of `RangeSlider`. | no small program shows it yet |
| `let [a, b] = [0.0, 0.0]`, changed in a loop, is 3 to 4 times slower than two `let`s with Cranelift. | Two `let`s in hot code. | velt #5569 (comment) |
| A regular expression written in a function is compiled each time it is reached: `return /[\p{L}\p{N}]/u.test(s);` takes 88 µs a call, with `const LETTER = /[\p{L}\p{N}]/u;` in the module and `return LETTER.test(s);` 0.14 µs; `/[a-z0-9]/i` 14 µs against 0.17 (2,000 calls with one letter each, Cranelift, release). Filtering 200 names took 33 ms by it. | In code that runs often it is a constant of the module (`packages/code/src/pick/fuzzy.velt`). | velt #7654 |
| `for (const d of [a, b])` takes memory each time it is reached, in debug and with Cranelift, not with LLVM. | In code that runs in each step or picture a function called once for `a` and once for `b`. | velt #6661 |
| `{ ...state }` of an object signal ends the program where nothing says the copy's type: "the value is not a (…) => void (it is undefined)". The type has `$set`, which isn't among the names that the signal lists. | Apps write the type: `const copy: State = { ...state, name: "b" }`. | no fault of Velt's |
| `ForeignLoop.polls()` says how many tasks ran in a turn of the event loop, but microtasks and what stands in a `.then` aren't among them. | Each turn looks at the objects and arrays in the state, also one with only a mouse move (core's `turn.velt`): 0.1 ms for 1,000 objects. | velt #5668 |
| A write through `any` of a value that the field's type doesn't hold (`"cc"` in `"aa" \| "bb"`) ends the program; it isn't thrown. | `attempt.velt` asks first, with `catchPanic` and the value that is there, and the component's `errorScope` gets an error with the field's name (Velt prints the panic too). | tried on 2026-12-24 with velt `ab864d8133` |
| A task that touches a module's state (a `let`, a list or map that changes, so also a signal's `.value`) holds one lock for the whole program until its next `await`, and takes it again after each `await`, whether it still needs it or not. Long work on another thread then stops the window's. Constants, lists of them too, take no lock. | Such work gets what it needs as its input: the docs of core's `background` say so, and media's `png.velt` does. | velt #1487 |
| An arrow function in a field's default, also inside a call. | A function with a name, at the top level of the file: `clock: () => f64 = seconds`; one that needs `this` is set in the constructor. A workaround for a fault in Velt. | told Velt |
| No type says "struct". | `[Readonly<T>] extends [T]` holds for object types only (`SignalOf` in reactive's `signal.velt`). | velt #5165 |
| A package can't ship a prebuilt library. | wgpu is opened with `dlopen`. | velt #2473 |
| A closure turned into `any` that changes what it captured is refused ("closure modifies captured") as soon as a promise anywhere in the program brings a value from another thread in which there may be an `any`: an `Error` has one, its `cause`. | What such a promise gives is plain data: scene3d decodes images into `Decoded \| string`, not `Error` (`gltf/materials.velt`). | not yet |
| Closures that never go to another thread are refused ("this closure modifies captured …, so it must stay on the task that created it") because of a `spawn` elsewhere in the program. The compiler compares function types by their shape, and a type parameter is like any type: `(input: In, context: Context) => T` is so each closure with two arguments of which one is generic, with all that it captured. `velt check` passes; `velt build` and `velt test` say it. | core's `background` has a third argument of a class of its own, `Mark`, which no other function has. Without it the gallery has 33 such errors. | told Velt |
| The same refusal, for every closure of an app that changes something, once a `signal` holds an object in which there are functions somewhere: a class with an `Editor` in it. 32 errors came from one such signal, none at its place. | The object stands beside a signal that counts its changes: `Held` in `packages/workbench`, as core's `AppWindow` has it for its place. | not yet |
| A constant of a module that is made by a call, as each component is, stays in the program though nobody reads it: an app that uses the tree of `velvet-kit` has its calendars and colour fields too. | What an app uses of the kit is imported by its file, `velvet-kit/tree`, as `packages/workbench` does. | velt #7196 |
| The same comes from a `spawn` whose promise is what a `useData` waits for, once the program has a `Proxy` and a write `thing[name] = value` through an `any`, as every app of ours has; and from a `background` whose function uses a signal from around it. | `useData` takes no `background`, and the docs of `background` say that a signal's value is given to `run`. | velt #2952 |
| "a function of this generic function type names a type-level form …", at `array.velt:1:1` of std, for a small program that makes an object signal (`signal({ name: "x" })`) with reactive alone. | None is known. Our apps and tests, which have core or `velt test` around it, build. | velt #6663 |
| "This closure modifies captured … it is sent on a channel here", for closures that no thread but the first ever sees, once a program awaits certain promises: `exists(…)`, or one of its own that brings an object with functions somewhere in it. It depends on the types of the whole program, so an edit elsewhere brings it or takes it away. `velt check` passes; `velt test` and `velt build` say it. | `existsSync` in scene3d's `gltf.velt`; `loadInto`, whose promise brings nothing, for canvas3d's `<model>`. On Windows `openWrite` is such a promise too, with Velt `15aca88c98` as before: golden and Hearth's tests write with `writeFileSync`. | told Velt |
| Velt collects rings of objects, but not one that goes through a function: an object that keeps a function which holds that object (`a.f = () => a.v`) stays for ever, with all it has. Velt's `cycles.md` says so, under "What stays allocated". | `dispose` lets go of such a function, as a stage does of its focus's (core's `stage.velt`). Not by a table of the living ones at a module's top level: with one of stages each picture took 29,000 instructions more, 3 % of its time. `packages/heapcount/tests/stays.test.velt` finds such rings. | velt #3119 |
| A cast from `any` to a class with a type argument is exact (a `Signal<f64>` is no `Signal<Vec3 \| f64>`); its fields can be read through `any`. | An attribute of canvas3d takes a signal of one type only: `Bind<Vec3> \| f64`. | velt #924 |
| The `constructor` of a std error such as `IoError` can't be read through `any`: "not supported yet". The walk over what the signals hold does that, so an error in a signal ends the program at the next turn. | No `Error` in a signal: canvas3d's `<model>` keeps a count there, and the error in a field. | velt #926 |
| A component's type parameter doesn't take its default (`function Select<T, V = T>`) in an element, though a plain call does: "cannot infer type parameter `V` of component". | `<Select<string, string> …>` where neither `defaultValue`, `itemValue` nor `model` says it. | velt #6199 |
| A method `draw(): Element` of one class forbids every property of the type `() => Element` whose value isn't written in the literal, in the whole program: "it has the type of method `draw`, which may use `this`, so it is not supported yet". Seen with `List`'s `header` in core's tests; a small program doesn't show it. | No method of a type that props have: a getter gives the function (`ToastItem.drawing`). | no: no small program |
| `velt check` of a whole package says that a constant "is read before its initializer runs", in modules that `src/lib.velt` doesn't reach: it takes those by name, not after what they import. Programs start in the right order. Seen in `packages/heapcount`, and in `packages/code-languages` with all that has it among its own: `velvet-workbench`. There is no ring of imports. | Nothing: it is to be passed over there. `velt check <file>` is right: `packages/code-languages/src/all.velt` and `src/themes/all.velt` reach all languages and themes. (A `lib.velt` that leads to them mends the check, but then each program that imports it has 5 MB of grammars more.) `scripts/check.sh` doesn't meet it: it builds. | velt #6346 |
| A closure that changes an object it captured, by a method of that object, takes a block of memory more when it is made (since velt #5962). A checkbox and a switch of the kit take six to seven blocks more for that. | Nothing: `packages/heapcount/tests/controls.test.velt` allows them, and its limits come down again with the mend. | velt #6408, mended by velt #6431 (in review) |
| A method that takes a `NativeHandle`, reached through `any`, ends the compiler: "ICE: expected a function definition". Since 15aca88c98 that is also so where a function in an `any` gives an object of that class, or one that leads to it, and is called: a component's prop `deck: () => Deck`, whose mixer leads to `Group.numberIn`. | Such an object is no prop, and no prop gives it: the component is made for it (`playerOf(deck)` in `apps/player/src/player.velt`). | being mended in Velt, no number yet |
| The compiler ends with "VIR verification failed" when a file imports from a module by `import type` alone, and that module takes a value from one with a constant made by a spread (`["x", ...FEW]`). | Such a file doesn't import from "velvet" by type alone: `piecesOf` is in tune's `insert.velt` for that. | velt #6804 |
| An object of a class given where an object type is wanted ("expected Read, found Known") compiles in one program and is refused in another, by what else is in it. The refusal is meant. | A literal with the fields: `{ tags: known.tags, code: known.code }`. | velt #5160 |
| As soon as one caller in the program passes a function that can throw, all who pass one that can't give it an adapter on the heap, one at each call: `sender.update(…, look)` took a block of memory for each update. | Core's `heard.velt` catches inside the function it passes, and throws after the call. | velt #6778 |
| A pair in a type that can be reached by name from an `any`: a public field of `Field` that held a `[i64, i64]` made each `[i64, i64]` of the program a block of memory, in the reactive graph and in the layout of texts too: 8 more for each change on a page without a field. | `Field.composes` says only whether there is something. | not yet |
| A function that is given a prop, called in the render of a component, can change what the setup takes. While the kit laid a part's `style` over its own by core's `overlaid`, each closure of the setup held the props by itself; since the kit's `over` calls that one and keeps what came of it (`packages/kit/src/over.velt`), the setup puts them in a box that they share: one block more for each component that is made, a slider 177.5 for 176.5, a section, of three such, 425 for 422. Drawn again and ended they take what they did. Seen in who calls the allocator; the reason isn't known. | The two limits for that are 1 and 3 higher. | no: two small programs didn't show it |
| What more is in a program can change how the rest of it is compiled: which small functions are put inline, and with that how often it takes memory. With the kit's `Table`, on a page without one, each control took two blocks more to be drawn again (`packages/heapcount/tests/controls.test.velt`: a checkbox 131 for 129). Another type in it took them away, and `TreeView` brought them back. | Its three limits for that are 2 higher. | no: no small program |
| Once `forEach` is called on an `any` somewhere, and an object becomes an `any` whose type leads to a `Map` or a `Set` by names that can be read from outside, every `for … of` over any map or set in the whole program takes a block of memory, one a loop. Core always has the first: reactive's `contents.velt` reads what is in a map that way, and by `keys()`, `entries()` or `next()` it is the same; `for … of` and `Array.from` don't take an `any`. For the second a public getter from `Stage` to a `Map` was enough, and so was a component's prop that is a function with a `Set` as its parameter, which nobody need call. In the same programs an object written out as a field of another in a call, `begin({ clear: { r, g, b, a } })`, was on the heap too: found by a debugger, the reason isn't known. | `Stage` keeps its `Hearing` to itself, and its `Ears` too, by which one comes there (`earsOf` finds those of a stage). `velt test tests/lines.test.velt` in heapcount shows such a way in some minutes, with one block where there was none. What scrolls is a list beside its map (`Scrollers`), as each picture and `stage.due` go through it; scene3d's passes share one constant. heapcount's `with-kit` hears of both. | the loops: mended by velt #6842, with the next pin |
| A program can't take in a file's text when it is built: a grammar, a theme, a schema. | A tool writes it as a string constant into a module (`packages/code-languages/tools/generate.py`). | velt #7160 |

Not filed, because no small program shows it yet:

- One function with 400 of our components took LLVM more than 7 minutes. The same shape without our
  packages grows in step with its size. We keep pages to tens of components.
- Our JSX runtime failed to tell function types in a union apart; a small program does it fine. Worth
  another try, since it would replace the one wide type `Fn` (E6).

Costly: a `Map` as a field of a class that components share (`defineInjectable`, `defineProvide`) made Velt compile each
map, and many a class, of the whole program with the checks for a Proxy that may stand in for it. With one in tooltip.velt's
`Group`, `apps/hello` grew from 2.8 to 4.5 million lines of VIR, and one method of the 3D engine, which has nothing to do
with it, from 168 to 2,685 lines. With a list in its place all is as before. By which way the map gets there isn't known:
keeping the value itself out of `any` and `object` changed nothing. heapcount's `frames.velt` hears of it: a warm
picture takes memory then.

Costly: a spread of one `Style` over another. Something in our programs may be a Proxy (what a signal holds), whose `get` may
throw, so each field that is read has a way out of its own that lets go of all the fields before it: the square of the fields.
The kit's `over`, 20 lines, was 9.3 MB of the gallery by Cranelift, and `viewOf` 4.1 MB for each type of its props; one spread
with a field or two after it is still 1.4 to 2.0 MB (velt #6744). So `overlaid` in core lays one over another field by field, in
one place, and the kit uses that.

Costly, and decided for the whole program, so a package's own tests may not show it (run heapcount's
`all.test.velt` whole, never with fewer files in it):

- **A `[f64, f64]` that a function returns is on the heap** in a program that writes to one somewhere, or casts an `any`
  to a type with one in it, as core does with props (velt #5970). Code that runs in each picture returns a `struct`.
- **A list that is taken apart at once is made on the heap in three forms**: when it is of `f64` numbers written out
  only, set again later or not, `let [cos, sin] = [1.0, 0.0]`, when `?:` chooses it, `const [x, y] = down ? [a, b] : [b,
  a]`, of any type, and when it is said to be an array, `const [a, b]: i64[] = [x, y]`. It cost each box six blocks and
  more when the width of its window changed (heapcount's `width.test.velt`). Counted with heapcount: 100 in 100 calls in
  a program of its own, debug and Cranelift, 0 by LLVM; the first form 200 in a program with core, debug. One variable
  in it, `[x, 1.0]`, or `i64` numbers, `[0 as i64, 1 as i64]`: 0. In code that runs in each picture or with each move of
  the pointer: a line for each.
- **`options: Options = {}` is a new object for each call that gives none**, and a pair from a function that a lock's `with` runs,
  `const [a, b] = q.with((q) => […])`, is a new list. By itself a small program takes nothing for the first and a block for the
  second; with a `Stage` in it, as in every app, a block and two, also by LLVM. In what runs in each picture or for each event: a
  constant that is only read, and a number (`scene.velt`, `inbox.velt`).
- **`Math.hypot(x, y)`, and each function with a rest that is empty**: once two objects anywhere in the program share one
  `f64[]`, 100 in 100 calls, debug, and 0 without that, in a program of its own; `velt build --emit vir` shows the empty
  rest go to the heap. By LLVM 0 there, but 100 in a program with core, why is open. core has `lengthOf(x, y)`; elsewhere
  `Math.sqrt(x * x + y * y)`.
- With a timer or a task in the program each lookup of a module's variables costs about 15 ns by Cranelift, 1 to 2 ns by
  LLVM, and a function that uses several in the order in which they are declared looks up each (velt #6010). In hot code
  take them into locals first, the last declared one first. Not worth looking for: what ships is built by LLVM.
- A function taken out of an `any` is called through a converter, 4 to 5 times slower, once an object with a method that
  throws is given to an `any` (velt #5958). Give such a function the whole loop, not one element.
- `Map.delete` keeps the key alive until the map tidies itself up (velt #5942): no leak, but it looks like one.
- **A chain of calls, `a.f().g().h()`, takes twice as long to check with each link** in a program with a `Proxy`, which every app
  of ours is: 20 links take 16 s, 10 half a second, in each round of the check. Not filed yet. At most six or so in a row, then
  a name: `surfaceShader` in scene3d's `shader.velt` had 16, and that was a quarter of the check of a program with the engine.
- What is inlined hangs on the whole program: a small function that gets more callers may become a real call everywhere.
  So **versions that are compared for speed get a program each**, and run in turns: side by side in one program they
  slow each other down. A small function of a hot loop can be marked `@inline("always")` (`velt/compiler`).

By design, and met with a `Proxy`: an object passed as a narrower or an all-optional type (`{ width: 3.0 }` as
a `Style`) is a copy, so a program that also writes a field through `any`, or lists an `any`'s keys, is refused
wherever such a copy is made of an object still in use. That is every program with a constant style, and SignalX
keeps `props` one object by writing its fields. So `props` is a typed `Proxy` whose `get` reads the newest object
the parent gave: nothing is written through `any`, and a typed `Proxy` in the program makes such copies views.
Where names are needed, `Object.keys(p as Record<string, any>)` is allowed.
- **In a program with `<canvas3d>` an error thrown in a function given as `model` ends the program**, with every `try` around
  it (velt #5681, mended for all else). The compiler says so: "this `catch` misses what a function called through `any`
  throws", at canvas3d's `Beat`. It takes a handler that is kept in a table for one that runs on other threads, can't have
  that, and leaves such errors out of the whole program. It is only a function whose type is lost: what a setup, an effect,
  a handler, a `ref` function, a load, `onFrame` or `useFrame` throws is caught there too.
- An element's `ref` takes a `ref()` only, a component's a function too. SignalX takes both on both. Attribute
  values are one union, and that can hold one function type (`Fn`): `(element: UiElement | null) => void` beside it
  is refused ("not assignable to `JSX.AttrValue`").
- `<input model={props.model}>`, a component's own passed on, doesn't compile: write `model={() => props.model.value}`.
  Were `Model<string>` in that union too, taking the `Style` out of it would be "a cast that makes a view of another
  object", and with one of those anywhere in a program, `{ ...style }` is refused everywhere in it.
- A method that changes its object, and is given a function that uses the same object, takes memory for that function at each
  call, also when it only calls it and never keeps it. One that changes nothing takes none, and writing to an `Atomic` of the
  object doesn't count: so `World.eachBody` and its like (`velvet-physics`) keep their mark in one.

**Wish: a typed array that is a `Proxy`, and `{ ...todo }` of a typed one** (velt #823). In SignalX all objects and
arrays in the state are proxies. Here only the object that `signal({ … })` gives is one; what is in it, or in any
other signal, is the app's own, followed as a whole and compared with what it held (reactive's `object.velt` and
`contents.velt`). That is done at the start of a flush, after what ran in it, at the end of each turn of the window's
loop in which anything ran, and when a handler reads a computed value. So a change is shown whoever made it, and
apps are written as with SignalX. It costs a look at everything that is followed, 1.7 ms for 10,000 objects of three
fields, and nothing in an idle window. What differs:
- Who reads `state.user.name` hears of `state.user.age` too, and who shows a list renders when a field of a row changes.
- After `const user = state.user` in a setup, the render, and the effects and computed values made after it, hear of any
  change in `user`, whether they use it or not.
- A copy of the object that `signal` itself gave needs its type: `const copy: State = { ...state }` (above). `state.$set({ … })`
  sets all of it.
- `signal([1, 2])` has a `.value`.
- `const user = state.user` outside a setup, in a module say, and read by a render through that variable alone: nobody
  knows that it is read. Read `state.user` in the setup or the render.

With such proxies `contents.velt` would go, most of `object.velt`, `App.onTurn`, and the search in `model`.
