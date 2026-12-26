# Velt gaps

What we met in Velt (main at `42aada81d1`), what we do instead, and where it is filed. Remove a
workaround when its issue is closed and the pinned compiler has the fix.
All of it, in order of weight and with what is no gap, is in the tracking issue velt #5676, kept by the integrator.

| Gap | What we do | Filed |
|---|---|---|
| What a program spawns without naming a worker runs on one thread, one after the other, in nearly every app of ours. Nothing fails, it is only slow: four tasks of a second each take four seconds on four cores. Velt does it as soon as a function is held as `any` somewhere in the program and some code can write through an `any`: a field of an object signal that is set (`state.name = "x"`) is that, and so is an array given to a call through `any`. | Name one: `spawn(work(), { worker: chooseThread().worker })` of velvet-threads (which wants to be told of the end: `runs.add(-1)`), or `background()` of core. All spawns of our packages do. | velt #7506 |
| `velt/gpu` has no vector of `u32`: three parts of a number at once have to be taken one by one. | Three `&` and three casts (`arrow` in `packages/materials`): 32 of the 334 instructions of its noise. | velt #7229 |
| `{ ...ROUND, duration: 4.0 }` of a constant that has an `as const` in it and no type written, in a program with a typed `Proxy`: the check starts over for "mismatched types", up to 4 times with core. | Write the constant's type: `const ROUND: Motion & { repeat?: bool } = …` (core's `unseen.velt`). | told Velt, with a small program |
| `return { shader, options: { ...options, cull, name } }` in a file of scene3d, `options` a type with twenty optional fields: all of scene3d's tests build, but canvas3d's don't, with an error in Velt's own `std/test/matchers.velt` ("method `test` takes 2 arguments but 1 argument was supplied"). Written out, or the fields assigned one by one, they build. No small program shows it so far, and another spread of the same type, in `effect.velt`, does no harm. | `depthOf` and `casterOf` in scene3d's `surfaces.velt` have one function that writes them out. (Assigned they are refused in a program that gives options of a narrower type, as one of our tests does.) | not yet: only our whole program shows it |
| JSX passes by the overloads of a function and takes the types of its implementation; a call takes them. | Components of their own: `MultiSelect` and `MultiCombobox` beside `Select` and `Combobox`. | velt #6455 |
| A module's constant whose value is a function stays in the program though nobody reads it; the same function in an object is left out. So who takes one component from the kit's index has all of them. | `velvet-kit/button` in place of `velvet-kit` where the size counts (docs/epics/E9-kit.md). | velt #7647 |
| JSX refuses a component whose props are a union; a call takes it. | The same: `MultiSelect`, `MultiCombobox`. | velt #6456 |
| A component whose model is a pair, `Define.Model<[f64, f64]>`, makes every other control of the program take more memory: a checkbox that is drawn again 157 blocks in place of 129, a switch 374 in place of 317. | A struct: `SliderRange` of `RangeSlider`. | no small program shows it yet |
| `let [a, b] = [0.0, 0.0]`, changed in a loop, is 3 to 4 times slower than two `let`s with Cranelift. | Two `let`s in hot code. | velt #5569 (comment) |
| A constant without a type, given where a colour or one for each side may stand, draws nothing: `const EDGE = { r: 0.0, g: 0.0, b: 0.0, a: 0.2 }` and `borderColor: EDGE`. Of `Struct \| Interface` it becomes the interface, without its fields, and nothing says so. | The type on the constant: `const EDGE: Color = …`. | velt #7635 |
| A built program holds the absolute path of each source file of a package it uses, in the text of its errors: the user name and folders of who built it. | Build what is given to others in a folder whose path says nothing. Look with `strings -a <app>`. | velt #7636 |
| `for (const d of [a, b])` takes memory each time it is reached, in debug and with Cranelift, not with LLVM. | In code that runs in each step or picture a function called once for `a` and once for `b`. | velt #6661 |
| `{ ...state }` of an object signal ends the program where nothing says the copy's type: "the value is not a (…) => void (it is undefined)". The type has `$set`, which isn't among the names that the signal lists. | Apps write the type: `const copy: State = { ...state, name: "b" }`. | no fault of Velt's |
| `ForeignLoop.polls()` says how many tasks ran in a turn of the event loop, but microtasks and what stands in a `.then` aren't among them. | Each turn looks at the objects and arrays in the state, also one with only a mouse move (core's `turn.velt`): 0.1 ms for 1,000 objects. | velt #5668 |
| A write through `any` of a value that the field's type doesn't hold (`"cc"` in `"aa" \| "bb"`) ends the program; it isn't thrown. | `attempt.velt` asks first, with `catchPanic` and the value that is there, and the component's `errorScope` gets an error with the field's name (Velt prints the panic too). | tried on 2026-12-24 with velt `ab864d8133` |
| A task that touches a module's state (a `let`, a list or map that changes, so also a signal's `.value`) holds one lock for the whole program until its next `await`, and takes it again after each `await`, whether it still needs it or not. Long work on another thread then stops the window's. Constants, lists of them too, take no lock; but these do: a constant that is a function or an object of a class, and texts taken apart at once, `const [NEW, OLD]: [string, string] = [".new", ".old"]`. | Such work gets what it needs as its input: the docs of core's `background` say so, and media's `png.velt` does; levels' `save-book.velt` touches no such constant (`bench/save.velt` shows how long the first thread is held). | velt #1487 |
| An arrow function in a field's default, also inside a call. | A function with a name, at the top level of the file: `clock: () => f64 = seconds`; one that needs `this` is set in the constructor. A workaround for a fault in Velt. | told Velt |
| No type says "struct". | `[Readonly<T>] extends [T]` holds for object types only (`SignalOf` in reactive's `signal.velt`). | velt #5165 |
| A package can't ship a prebuilt library. | wgpu is opened with `dlopen`. | velt #2473 |
| Closures that never go to another thread are refused ("this closure modifies captured …, so it must stay on the task that created it") because of a `spawn` elsewhere in the program. The compiler compares function types by their shape, and a type parameter is like any type: `(input: In, context: Context) => T` is so each closure with two arguments of which one is generic, with all that it captured. `velt check` passes; `velt build` and `velt test` say it. | core's `background` has a third argument of a class of its own, `Mark`, which no other function has. Without it the gallery has 33 such errors. | told Velt |
| The same comes from a `spawn` whose promise is what a `useData` waits for, once the program has a `Proxy` and a write `thing[name] = value` through an `any`, as every app of ours has; and from a `background` whose function uses a signal from around it. | `useData` takes no `background`, and the docs of `background` say that a signal's value is given to `run`. | velt #2952 |
| The tests of the errors that core's `background` brings back (some thrown again, some through an `any`) make Velt refuse closures of other tests in the same program ("this async closure modifies captured …"), with the pinned version too. | `workers.test.velt` in core is a program of its own; into `all.test.velt` with the others when Velt takes it. | told Velt |
| "a function of this generic function type names a type-level form …", at `array.velt:1:1` of std, for a small program that makes an object signal (`signal({ name: "x" })`) with reactive alone. | None is known. Our apps and tests, which have core or `velt test` around it, build. | velt #6663 |
| The same comes from a `spawn` whose function is given an object, `spawn(piece(bytes, cell, limits), { worker })`: Lamplight's tests got such errors for closures that no other thread sees, or its check took more than 290 s for 90. Not every object does it. | levels' `aside.velt` gives the other thread bytes and numbers alone. With a pin that has Velt's mend (8894bad737 on its branch, where the direct call checks clean) `pieceAside` hands over `cell`, `head.side`, `numbers` and `limits` as they are again. `scripts/dev.sh check lamplight` says whether it helps: the package's own check and tests pass either way. | told Velt |
| "This closure modifies captured … it is sent on a channel here", for closures that no thread but the first ever sees, once a program awaits certain promises, as `exists(…)`. It depends on the types of the whole program, so an edit elsewhere brings it or takes it away. `velt check` passes; `velt test` and `velt build` say it. | `existsSync` in scene3d's `gltf.velt`. On Windows `openWrite` is such a promise too, with Velt `15aca88c98` as before: golden and Hearth's tests write with `writeFileSync`. | told Velt |
| Velt collects rings of objects, but not one that goes through a function: an object that keeps a function which holds that object (`a.f = () => a.v`) stays for ever, with all it has. Velt's `cycles.md` says so, under "What stays allocated". | `dispose` lets go of such a function, as a stage does of its focus's (core's `stage.velt`). Not by a table of the living ones at a module's top level: with one of stages each picture took 29,000 instructions more, 3 % of its time. `packages/heapcount/tests/stays.test.velt` finds such rings. | velt #3119 |
| A program that awaits `openRead(…)` of `velt/fs` builds, and ends while it runs with "panic: cannot copy a function value that captured a `Geometry`: it owns a resource ([Symbol.dispose]) without a clone() method", in closures that no other thread ever sees. It looks like the entry above on closures "sent on a channel", with another face. Seen with `<canvas3d>` beside any file read so (7 of 12 tests), with Velt `15aca88c98` and `77c93750f8`; two small programs with the same parts run. | `velvet-files` reads by C of its own (`native/files.h`), which also stands in for `readAt`, that Windows hasn't (velt #2755). Writing part by part, down to the disk, and renaming are its own too: Windows has no `openSync`, `writeSync` and `fsyncSync` either, and velt/fs's rename doesn't wait for the disk there. With both mended it can go. | mended by velt #7415, not in the pin yet: then the C may go once Windows has `readAt`, too |
| A cast from `any` to a class with a type argument is exact (a `Signal<f64>` is no `Signal<Vec3 \| f64>`); its fields can be read through `any`. | An attribute of canvas3d takes a signal of one type only: `Bind<Vec3> \| f64`. | velt #924 |
| The `constructor` of a std error such as `IoError` can't be read through `any`: "not supported yet". The walk over what the signals hold does that, so an error in a signal ends the program at the next turn. | No `Error` in a signal: canvas3d's `<model>` keeps a count there, and the error in a field. | velt #926 |
| `velt check` counts a callback's error as `never`, or says "the error type here is not known yet", where nobody in the checked files gives a callback that fails: `ready?.catch((e) => …)` in what a package exports. Builds take it. | The promise is awaited in `try` and `catch`, in a function of its own: `failing` in `packages/core/src/window.velt`. | velt #7300; the second message has no small program yet, velt #4825 is like it |
| A method `draw(): Element` of one class forbids every property of the type `() => Element` whose value isn't written in the literal, in the whole program: "it has the type of method `draw`, which may use `this`, so it is not supported yet". velt #6590 lifts it only where the program reads nothing by a computed name (`o[k]`); the kit does. | No method of a type that props have: a getter gives the function (`ToastItem.drawing`). | reported |
| The compiler ends with "VIR verification failed" when a file imports from a module by `import type` alone, and that module takes a value from one with a constant made by a spread (`["x", ...FEW]`). | Such a file doesn't import from "velvet" by type alone: `piecesOf` is in tune's `insert.velt` for that. | velt #6804 |
| A `@gpu` function of a package is refused for `Math.min`, `max`, `exp`, `cos` or `sin` of an `f32` ("calls native code: this can't run on the graphics card") when nothing that runs in the program calls the same: so a program that imports scene3d and draws nothing. | Five constants in scene3d's `sampling.velt`, one for each; a shader there that uses another word needs one more. They go when `nothing.test.velt` of ragdoll passes `velt check` without them. | velt #7371 |
| An object of a class given where an object type is wanted ("expected Read, found Known") compiles in one program and is refused in another, by what else is in it. The refusal is meant. | A literal with the fields: `{ tags: known.tags, code: known.code }`. | velt #5160 |
| As soon as one caller in the program passes a function that can throw, all who pass one that can't give it an adapter on the heap, one at each call: `sender.update(…, look)` took a block of memory for each update. | Core's `heard.velt` catches inside the function it passes, and throws after the call. | velt #6778 |
| A pair in a type that can be reached by name from an `any`: a public field of `Field` that held a `[i64, i64]` made each `[i64, i64]` of the program a block of memory, in the reactive graph and in the layout of texts too: 8 more for each change on a page without a field. | `Field.composes` says only whether there is something. | not yet |
| A function that is given a prop, called in the render of a component, can change what the setup takes. While the kit laid a part's `style` over its own by core's `overlaid`, each closure of the setup held the props by itself; since the kit's `over` calls that one and keeps what came of it (`packages/kit/src/over.velt`), the setup puts them in a box that they share: one block more for each component that is made, a slider 177.5 for 176.5, a section, of three such, 425 for 422. Drawn again and ended they take what they did. Seen in who calls the allocator; the reason isn't known. | The two limits for that are 1 and 3 higher. | no: two small programs didn't show it |
| What more is in a program can change how the rest of it is compiled: which small functions are put inline, and with that how often it takes memory. With the kit's `Table`, on a page without one, each control took two blocks more to be drawn again (`packages/heapcount/tests/controls.test.velt`: a checkbox 131 for 129). Another type in it took them away, and `TreeView` brought them back. | Its three limits for that are 2 higher. | no: no small program |
| A struct for the graphics card whose type is only known as an `any` is written number by number, a block of memory for each (445 ns for 8). Where the type is known `GpuBlock.write` copies it whole (velt #6544). | `GpuValue` takes its struct as an `any` still, and writes only when it is another; what is drawn in every picture is bound once (`GpuPixels.bind`). | mended in Velt; `GpuValue` is to use it |
| A `@gpu` function can't have the library's WGSL as its body. | `new Shader` puts it in place of what the compiler printed for `lit`, `sky`, `lamps` and `lamp` (scene3d/src/asked.velt), and throws when it doesn't find each once. | |
| In debug, once a program casts an `any` to `[i64, i64]`, also where that never runs, `for (const [k, v] of map)` over a `Map<i64, i64>` takes a block of memory for each entry; so for each type of pair. A release build takes none. | Nothing: no loop in a picture is hit. `map.values()` and `map.keys()` take none. | velt #7344 |
| An object written out as a field of another in a call, `begin({ clear: { r, g, b, a } })`, takes a block of memory in some programs in debug, by what else is in them. Found by a debugger; the reason isn't known. | scene3d's passes share one constant. heapcount's tests of warm pictures hear of it. | |
| A program can't be started in a group of its own (on Windows: a job), so what it started can't be ended with it. | `packages/lsp` asks the system's `ps` what hangs on a server before it ends it, and ends that with `kill`; on Windows `taskkill /T`. | a wish, no number yet |
| A program that is started by its name alone is looked for in its `cwd` too: on Windows first of all, elsewhere where `PATH` has an empty or relative entry. | `packages/lsp` looks through the full paths of `PATH` itself, and gives a full path. | as Node does it; no number yet |
| With a `spawn` in `Folder.look` of velvet-files, whose task finds a file in a folder, `velt check` and `velt test` of heapcount take five times as long and refuse some 120 closures as "this closure changes captured …, so it must stay on the task that created it … stored in a `Stage`, which is passed here to a function that runs it on other threads". None ever leaves its thread. What the task takes, gives and does can each be made plain, and it stays so; the other `spawn` of the package, of `bytesOf`, brings none of it. | `Folder.look` asks the disk where it is called. | mended by velt #7415, not in the pin yet |
| A class that holds a `Mutex` by value, or a list of them, can't be read when it is in `shared(…)`: "no field `k` on type `shared<A>`", for each of its fields, also a plain number. That it can't is meant; that it says so isn't. | A field of the type `shared<Mutex<L>>`. The physics' helpers need neither: they are given lanes by a `Channel`, which moves them. | velt #7484 |
| A bare `null` in a constant without a type, `const ONE = { name: "one", start: null }`, is `any`. When it goes by a spread, `{ ...ONE, model }`, to where `Stride \| null` is asked for, a program in which something goes to another task and something is written through an `any` may be refused: "this closure modifies captured …, so it must stay on the task that created it", for closures that never leave their thread. In a test of saltlight 32 errors after 414 s and 74 rounds of the check. | Give it its type: `start: null as Stride \| null`. `velt check` then lets that test through: 74 s, 15 rounds. | told Velt, to be mended there; no small program of ours shows it |
| A task on another thread that reads a module constant which is a regex, a `Record`, a `Map`, an object of a class, an array of objects, structs or texts, two numbers at once (`const [A, B] = …`) or worked out (also `512 * 1024` in an object), or a `let`, has Velt's one lock for all of these from then on whenever it runs. No other such task runs meanwhile, and the app's own thread stands still: 438 ms while a tree of `packages/plants` was drawn. Free are numbers, texts, structs, objects and arrays of numbers written out. | Tasks read none: a `switch` in place of a list, two constants in place of a pair, or who starts the task reads it and passes it in (`aside.velt` of `packages/levels`). A `beside.test.velt` in plants, levels and fine measures the longest pause. | velt #1487, #6482 |
| One cast of an `any` to an array, as `v as f32[]`, anywhere in a program, and each access to any array of that type in the whole program looks whether that is a view of another: a loop takes about twice as long, `World.update` 0.97 ms and not 0.51. A function that takes an array and is called through an `any` does the same. | `velvet-gpu` holds what goes through an `any` in a class with a private field and a method (`held.velt`); `scripts/no-views.sh` looks at built programs. A `GpuFunction` over arrays that runs on the processor still brings views. | velt #7696 |
| Where a program makes a `Proxy` anywhere, as each with components does, every class that an `any` is cast to may be one: each read of a field that isn't private asks for it, and the arrays among those fields may be views in the whole program, as above. `World.update` takes 1.31 ms in such a program with one `v as World`, and 0.52 without. `<canvas3d>` makes such casts, for a world, a camera, geometries and materials. | None yet: the apps with a `<canvas3d>` pay for it. | velt #7708 |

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
- A style that is a constant and is changed in place isn't shown, though the render runs for another reason: it is the same
  object, and is compared only where something follows it. One in the state, `state.box.width = 60.0`, is.
- Who reads `state.user.name` hears of `state.user.age` too, and who shows a list renders when a field of a row changes.
- After `const user = state.user` in a setup, the render, and the effects and computed values made after it, hear of any
  change in `user`, whether they use it or not.
- A copy of the object that `signal` itself gave needs its type: `const copy: State = { ...state }` (above). `state.$set({ … })`
  sets all of it.
- `signal([1, 2])` has a `.value`.
- `const user = state.user` outside a setup, in a module say, and read by a render through that variable alone: nobody
  knows that it is read. Read `state.user` in the setup or the render.

With such proxies `contents.velt` would go, most of `object.velt`, `App.onTurn`, and the search in `model`.
