# Velt gaps

What we met in Velt (main at `15aca88c98`), what we do instead, and where it is filed. Remove a
workaround when its issue is closed and the pinned compiler has the fix.
All of it, in order of weight and with what is no gap, is in the tracking issue velt #5676, kept by the integrator.

| Gap | What we do | Filed |
|---|---|---|
| `velt fmt` can wrap `x = unsafe { f(…) }` so that `unsafe` is no longer right after its `// SAFETY:` comment; the file then doesn't compile. | Keep the call on one line. | velt #5559 |
| `velt/test` has no `toBeCloseTo`. | A `near()` helper in the tests. | velt #5561 |
| `["a" as const, "b" as const]` is `string[]`. | `["a", "b"] as T[]`. | velt #5562 |
| An arrow function that spreads a module-level constant and sets a string-union field crashes the compiler. | Write the fields out, or use a `function`. | velt #5565 |
| `const [x, y] = c ? [a, b] : [b, a]` is slow with Cranelift (3 times), not with LLVM. | Choose each value by itself in hot code. | velt #5569 |
| `let [a, b] = [0.0, 0.0]`, changed in a loop, is 3 to 4 times slower than two `let`s with Cranelift. | Two `let`s in hot code. | velt #5569 (comment) |
| `for (const d of [a, b])` takes memory each time it is reached, in debug and with Cranelift, not with LLVM. | In code that runs in each step or picture a function called once for `a` and once for `b`. | velt #6661 |
| A static method can't have the name of an instance field. | Another name. | velt #5613 |
| A component that uses itself (`P & { children?: … }`, a recursive generic value) crashes. | E6 has the way round; fixed in 0.7.0. | velt #5570, #5576 |
| `{ ...x }` of a typed proxy, as every object of a signal is, ends the program. | E6 has the way round; being worked on. | velt #823, #4711 |
| `keyof` of a struct isn't supported, so a generic type can't ask what fields it has. | E6. | velt #5165 |
| An optional field read through `P & { x?: T }` in a generic function reads the wrong memory and crashes. | `P extends { x?: T }`. | velt #5570 |
| `{ ...props }` of a typed `Proxy` panics: "not supported yet (#823)". | Components name the props they pass on. | velt #823 |
| A `string[]` isn't converted to an array of a union in a module-level constant, not even inside an arrow there. | The JSX types take one array type, `Element[]`; map to JSX, not to strings. | velt #480 (comment) |
| `infer` in the parameter type of a function that a generic function returns crashes the compiler ("no impl of interface"). | A mapped type renames `__slots` to `slots` and `__exposed` to `ref` (core's `component.velt`). | velt #5588 |
| A local component used inside its own slot: "cannot move … already borrowed by this call". | Declare components in a module, not in a function. | velt #5589 |
| An object without a type (`const box = { width: 3.0 }`) is taken as a `Style`, though its field is narrower, `f64` for `f64 \| string`, once the program has a `new Proxy(…) as T`, which every app of ours has. It then stops every `{ ...t }` of a `Style` in the program from compiling; without a `Proxy` it is refused where it is given. | Our packages never spread a type an app can pass. Apps write the type: `const box: Style`. | velt #4730, #5679 |
| `velt test --filter` passes a file by that doesn't import `it` itself. | A program of many test files imports it, unused (`tests/all.test.velt`). | velt #5666 |
| A turn of the event loop doesn't tell how many tasks it polled. | Each turn looks at the objects and arrays in the state, also one with only a mouse move (core's `turn.velt`): 0.1 ms for 1,000 objects. | velt #5668 |
| Reading `props.children` in `component` itself crashes a component that uses itself. | A generic function of its own reads it (`childrenOf` in core's `component.velt`). | velt #5570, fixed in 0.7.0 |
| `raw[key as keyof T] = value as T[keyof T]` crashes (exit 139) when `T` is a `Record`, and in a program with a `Proxy` for the first field of a `T` whose fields all have one type. | Not used: an object signal keeps its fields in a map (reactive's `object.velt`). | velt #5654 |
| A write through `any` of a value that the field's type doesn't hold (`"cc"` in `"aa" \| "bb"`) ends the program; it isn't thrown. | `attempt.velt` asks first, with `catchPanic` and the value that is there, and the component's `errorScope` gets an error with the field's name (Velt prints the panic too). | tried on 2026-12-24 with velt `ab864d8133` |
| A write through a cast of an object's type to `Record<string, any>` stores garbage in number fields. | Never done; we only read that way. | velt #5655, fixed in 0.7.0 |
| A function that can throw, with a struct in the union it gives, read back through `any` with its own type, panics ("the value is not a () => Element (it is a function)"). | Our JSX functions can throw (`MOST` in core's `node.velt`). | velt #5687 |
| `keyof` of a struct or class is refused, and no type says "struct". | `[Readonly<T>] extends [T]` holds for object types only (`SignalOf` in reactive's `signal.velt`). | velt #5165 |
| `JSON.stringify(state)` of an object signal is refused: its type has `$set`, a function, which JS leaves out. | `const plain: State = state;` first. | velt #5558 (comment) |
| `import type` in a JSX runtime puts the named module's constants, and all they reach, into every program with JSX. | Each package's tags have their types in `src/intrinsic.velt`, a module without constants. | velt #5764 |
| `cond ? [] : [...xs]` inside a spread is an array of `never`. | The branches swapped. | velt #5737 |
| On Linux a debug build loses the system `links` of a C library built from `sources`: the program doesn't start ("undefined symbol"). | `native/linux` opens Wayland's and X11's libraries with `dlopen`, which it wants anyway. | velt #5712 |
| A task that touches a module's state (a `let`, a list or map that changes, so also a signal's `.value`) holds one lock for the whole program until its next `await`, and takes it again after each `await`, whether it still needs it or not. Long work on another thread then stops the window's. Constants, lists of them too, take no lock. | Such work gets what it needs as its input: the docs of core's `background` say so, and media's `png.velt` does. | velt #1487 |
| An object type has its whole text in the name of all that is made for it. An optional field of functions that take such types makes that a million letters, and macOS' linker takes none so long; hello's debug build is mostly names. | The kit's `Looks` is a `struct`, which has only its own name. `Style` can't be one: it has itself in it. | velt #5969 |
| A package can't ship a prebuilt library. | wgpu is opened with `dlopen`. | velt #2473 |
| A closure turned into `any` that changes what it captured is refused ("closure modifies captured") as soon as a promise anywhere in the program brings a value from another thread in which there may be an `any`: an `Error` has one, its `cause`. | What such a promise gives is plain data: scene3d decodes images into `Decoded \| string`, not `Error` (`gltf/materials.velt`). | not yet |
| `this.#all.push(null)` on a `readonly #all: (Item \| null)[]` can leave the field's array as it was, whatever is pushed, and a loop until it is long enough takes all memory. Seen in one place, canvas3d's `addElement`; what else it takes isn't known yet. | The array gets a name first (`const all = this.#all`), and the length is checked after it (`canvas.velt`). | told Velt |
| Closures that never go to another thread are refused ("this closure modifies captured …, so it must stay on the task that created it") because of a `spawn` elsewhere in the program. The compiler compares function types by their shape, and a type parameter is like any type: `(input: In, context: Context) => T` is so each closure with two arguments of which one is generic, with all that it captured. `velt check` passes; `velt build` and `velt test` say it. | core's `background` has a third argument of a class of its own, `Mark`, which no other function has. Without it the gallery has 33 such errors. | told Velt |
| The same comes from a `spawn` whose promise is what a `useData` waits for, once the program has a `Proxy` and a write `thing[name] = value` through an `any`, as every app of ours has; and from a `background` whose function uses a signal from around it. | `useData` takes no `background`, and the docs of `background` say that a signal's value is given to `run`. | velt #2952 |
| "a function of this generic function type names a type-level form …", at `array.velt:1:1` of std, for a small program that makes an object signal (`signal({ name: "x" })`) and no signal of a list. | None is needed in an app of ours: each has one. A small program adds `signal<string[]>([])`. | velt #6663 |
| "This closure modifies captured … it is sent on a channel here", for closures that no thread but the first ever sees, once a program awaits certain promises: `exists(…)`, or one of its own that brings an object with functions somewhere in it. It depends on the types of the whole program, so an edit elsewhere brings it or takes it away. `velt check` passes; `velt test` and `velt build` say it. | `existsSync` in scene3d's `gltf.velt`; `loadInto`, whose promise brings nothing, for canvas3d's `<model>`. On Windows `openWrite` is such a promise too, with Velt `15aca88c98` as before: golden writes with C's `fwrite` (`golden/src/write.velt`), Hearth's tests with `writeFileSync`, which takes bytes now. | told Velt |
| A cast from `any` to a class with a type argument is exact (a `Signal<f64>` is no `Signal<Vec3 \| f64>`), and its fields can't be read through `any`: "not supported for this value yet". | An attribute of canvas3d takes a signal of one type only: `Bind<Vec3> \| f64`. | velt #924 |
| The `constructor` of a std error such as `IoError` can't be read through `any`: "not supported yet". The walk over what the signals hold does that, so an error in a signal ends the program at the next turn. | No `Error` in a signal: canvas3d's `<model>` keeps a count there, and the error in a field. | velt #926 |
| `const [x, y] = f()[0]`, an element of an array that the call just made, reads it after the array was freed: the first number is another one, in release builds both, silently. The same with `{ x, y }`, with an assignment, and with a condition that is nothing but such a read, `if (f()[0].ok)`, also of `while` and `for`; the program is below. | Name the array first: `const all = f(); const [x, y] = all[0];`. | velt #6017, mended by velt #6023 |
| A component's type parameter doesn't take its default (`function Select<T, V = T>`) in an element, though a plain call does: "cannot infer type parameter `V` of component". | `<Select<string, string> …>` where neither `defaultValue`, `itemValue` nor `model` says it. | velt #6199 |
| `signal<any>(…)`: "`null \| undefined` alone as a type is not supported yet", as a conditional type of `any` is both its branches. | The value in a class of its own (`Held` in the kit's `items.velt`). | velt #6200 |
| A method `draw(): Element` of one class forbids every property of the type `() => Element` whose value isn't written in the literal, in the whole program: "it has the type of method `draw`, which may use `this`, so it is not supported yet". Seen with `List`'s `header` in core's tests; a small program doesn't show it. | No method of a type that props have: a getter gives the function (`ToastItem.drawing`). | no: no small program |
| `velt check` of a whole package says that a constant "is read before its initializer runs", in modules that `src/lib.velt` doesn't reach: it takes those by name, not after what they import. Programs start in the right order. Seen in `packages/heapcount`. | Nothing: it is to be passed over there. `velt check <file>` is right. | velt #6346 |
| A closure that changes an object it captured, by a method of that object, takes a block of memory more when it is made (since velt #5962). A checkbox and a switch of the kit take six to seven blocks more for that. | Nothing: `packages/heapcount/tests/controls.test.velt` allows them, and its limits come down again with the mend. | velt #6408, mended by velt #6431 (in review) |
| A method that takes a `NativeHandle`, reached through `any`, ends the compiler: "ICE: expected a function definition". Since 15aca88c98 that is also so where a function in an `any` gives an object of that class, or one that leads to it, and is called: a component's prop `deck: () => Deck`, whose mixer leads to `Group.numberIn`. | Such an object is no prop, and no prop gives it: the component is made for it (`playerOf(deck)` in `apps/player/src/player.velt`). | being mended in Velt, no number yet |

**Read after it was freed, velt #6017**: the pinned compiler prints `0 9`, then a number near 0 and 19, and nothing more.

```ts
const pairs = (n: f64): [f64, f64][] => [1.0, 2.0, 3.0].map((i): [f64, f64] => [n + i, n - i]);
const flags = (): { ok: bool }[] => [1, 2, 3, 4, 5, 6, 7, 8, 9].map((_) => ({ ok: true }));

const [x, y] = pairs(10.0)[0];
console.log(x, y);                                        // 11 9
let [a, b] = [0.0, 0.0];
[a, b] = pairs(20.0)[0];
console.log(a, b);                                        // 21 19
if (flags()[0].ok) {
  console.log("right");
}
```

**Wrong memory in safe code, velt #5596** (a regression, to be fixed before 0.7.0): a closure whose result is a
union, converted to one with a wider union, loses what it captured. A debug build crashes when it is called; a
release build may go on with empty values. Our types can neither prevent nor refuse it, since the conversion is
made where the closure is passed, in the app's own code:

```tsx
const head = (): string | null => names[0];               // wrong: converted where it is passed
<Card slots={{ head }} />
const head = (): Element => names[0];                     // right: the wide type on the closure itself
<Card slots={{ head: () => names[0] }} />                 // right: written where the wide type is expected
```

A generic function that infers its type from the closure converts it too, which nobody would see in the app's
code; there even `() => string[]` for `() => K | null` crashes. So nothing of ours infers a type from a closure
that is kept, and `useData` differs from SignalX until this is fixed. To put back then, in core's `data.velt`:
- A key is text only. SignalX's may be a tuple too, `useData(() => ["user", id], ([, id]) => …)`, with the key's
  type inferred: `useData<T, K>(key: () => K | Falsy, fetch: (key: K, …) => …)`.
- `match` gives an `Element`; in SignalX it gives what its arms give, `match<R>(arms: MatchArms<T, R>): R | undefined`.

Not filed, because no small program shows it yet:

- One function with 400 of our components took LLVM more than 7 minutes. The same shape without our
  packages grows in step with its size. We keep pages to tens of components.
- Our JSX runtime failed to tell function types in a union apart; a small program does it fine. Worth
  another try, since it would replace the one wide type `Fn` (E6).

Costly: a `Map` as a field of a class that components share (`defineInjectable`, `defineProvide`) made Velt compile each
map, and many a class, of the whole program with the checks for a Proxy that may stand in for it. With one in tooltip.velt's
`Group`, `apps/hello` grew from 2.8 to 4.5 million lines of VIR, and one method of the 3D engine, which has nothing to do
with it, from 168 to 2,685 lines. With a list in its place all is as before. By which way the map gets there isn't known:
keeping the value itself out of `any` and `object` changed nothing. heapcount's `frames.test.velt` hears of it: a warm
picture takes memory then.

Costly, and decided for the whole program, so a package's own tests may not show it (run heapcount's tests as one
package, never file by file):

- **A `[f64, f64]` that a function returns is on the heap** in a program that writes to one somewhere, or casts an `any`
  to a type with one in it, as core does with props (velt #5970). Code that runs in each picture returns a `struct`.
- **A list that is taken apart at once is made on the heap in two forms**: when it is of `f64` numbers written out only,
  set again later or not, `let [cos, sin] = [1.0, 0.0]`, and when `?:` chooses it, `const [x, y] = down ? [a, b] : [b, a]`,
  of any type. Counted with heapcount: 100 in 100 calls in a program of its own, debug and Cranelift, 0 by LLVM; the first
  form 200 in a program with core, debug. One variable in it, `[x, 1.0]`, or `i64` numbers, `[0 as i64, 1 as i64]`: 0. In
  code that runs in each picture or with each move of the pointer: a line for each.
- **`Math.hypot(x, y)`, and each function with a rest that is empty**: once two objects anywhere in the program share one
  `f64[]`, 100 in 100 calls, debug, and 0 without that, in a program of its own; `velt build --emit vir` shows the empty
  rest go to the heap. By LLVM 0 there, but 100 in a program with core, why is open. core has `lengthOf(x, y)`; elsewhere
  `Math.sqrt(x * x + y * y)`.
- The functions made for a `type` have its whole text in their names, up to where macOS' linker gives up ("Assertion
  failed: (name.size() <= maxLength)", velt #5969). A type that has functions of large types in it is a `struct`.
- With a timer or a task in the program each lookup of a module's variables costs about 15 ns by Cranelift, 1 to 2 ns by
  LLVM, and a function that uses several in the order in which they are declared looks up each (velt #6010). In hot code
  take them into locals first, the last declared one first. Not worth looking for: what ships is built by LLVM.
- A function taken out of an `any` is called through a converter, 4 to 5 times slower, once an object with a method that
  throws is given to an `any` (velt #5958). Give such a function the whole loop, not one element.
- `Map.delete` keeps the key alive until the map tidies itself up (velt #5942): no leak, but it looks like one.
- From velt #5728 on, `list.length = 0` gives the list's memory back, so filling it again takes memory anew, when its
  elements are or hold objects of a class, or `any`, and the program has a `[Symbol.dispose]` or a generator anywhere, on
  whatever class. `pop()` keeps it: gpu's `function.velt`, scene's batches and platform's `Inbox` are emptied that way, as
  that is in every picture. Lists of numbers and strings keep theirs either way. A list of a union of plain values, as the
  `Inbox`'s, loses it in a program that draws a picture and keeps it in one that doesn't; why isn't known.
- What is inlined hangs on the whole program: a small function that gets more callers may become a real call everywhere.
  So **versions that are compared for speed get a program each**, and run in turns: side by side in one program they
  slow each other down. A small function of a hot loop can be marked `@inline("always")` (`velt/compiler`).

By design, and met with a `Proxy`: an object passed as a narrower or an all-optional type (`{ width: 3.0 }` as
a `Style`) is a copy, so a program that also writes a field through `any`, or lists an `any`'s keys, is refused
wherever such a copy is made of an object still in use. That is every program with a constant style, and SignalX
keeps `props` one object by writing its fields. So `props` is a typed `Proxy` whose `get` reads the newest object
the parent gave: nothing is written through `any`, and a typed `Proxy` in the program makes such copies views.
Where names are needed, `Object.keys(p as Record<string, any>)` is allowed.
- **An error of a function called through `any` can end the program ("Uncaught Error") although a `try` stands right
  around the call** (velt #5681). Whether it does is decided for the whole program: in some programs the compiler
  takes such calls as calls that never throw. One piece of code sets it off, called or not:
  - a function, an arrow function or a generator that calls through `any` and whose `throws` names a string, an
    object or a generic class;
  - a `switch` on what a `catch` caught;
  - a function value that comes back to the function that calls it in a `try`, with a call through `any` on the way.

  **For authors of apps**, until Velt has mended it: throw `Error`, or plain classes of it, never a string or an
  object; and where functions call each other round through a function type, write what it throws into the type:
  `const go: (n: i64) => void throws any = …`. Else one such function can keep `errorScope`, or a `try` of yours,
  from catching errors elsewhere in the program.

  To call a function that you hold as `any` so that its error can be caught in such a program too, give it and cast it
  back by one and the same alias. The type written out again, or the alias of another type, doesn't do:

  ```ts
  type Get<T> = () => T;
  const typed: Get<string> = () => { throw new Error("no"); };
  const held: any = typed;
  (held as Get<string>)();      // its error can be caught
  (held as () => string)();     // ends the program
  ```

  In core it concerns a function given as `model`: its type is lost on the way through a component's props, while handlers
  (`Fn`) and functions as `ref` (`Told`) are called by the alias they were given as. **So today an error thrown in a
  `model` ends the program.** One thrown in a setup, an effect, a handler, a `ref` function or a load reaches the
  `errorScope`. What sets it off is in `run` (`window.velt`), so it is in every app; we don't know what it is. Two more
  places did, and look a little odd since: `refer` (`ref.velt`) gives an error back instead of throwing it, and a
  stage's app begins outside of `Scope.run`.

  Tests that throw at each place, in core (`tests/async.velt`) and in an app (`apps/hello/tests/errors.test.velt`), show
  what is caught. `VELT_SEMA_TIMINGS=1 velt check` prints "any_calls started over without the flag" for such a
  program, but not for every one.
- An error can't leave a proxy's `get` or `set` at all: a wrong `model` tells the component's `errorScope` itself.
- An element's `ref` takes a `ref()` only, a component's a function too. SignalX takes both on both. Attribute
  values are one union, and that can hold one function type (`Fn`): `(element: UiElement | null) => void` beside it
  is refused ("not assignable to `JSX.AttrValue`").
- `<input model={props.model}>`, a component's own passed on, doesn't compile: write `model={() => props.model.value}`.
  Were `Model<string>` in that union too, taking the `Style` out of it would be "a cast that makes a view of another
  object", and with one of those anywhere in a program, `{ ...style }` is refused everywhere in it.
- A `WeakRef` to an object that a closure of its captures an `X | null`, `X` a class, can end the compiler ("VIR
  verification failed: … invalid projection Field(1) on Ptr"). So core's tests with a `WeakRef` (`leaks.velt`) are a
  part of the small test program, not of the big one.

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
- `{ ...state }` of the object that `signal` itself gave ends the program ("not supported yet (#823)"); of anything in it,
  it works. `state.$set({ … })` sets all of it.
- `signal([1, 2])` has a `.value`.
- `const user = state.user` outside a setup, in a module say, and read by a render through that variable alone: nobody
  knows that it is read. Read `state.user` in the setup or the render.

With such proxies `contents.velt` would go, most of `object.velt`, `App.onTurn`, and the search in `model`.
