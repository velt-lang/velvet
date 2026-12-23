# Velt gaps

What we met in Velt (main at `3187572aa8`), what we do instead, and where it is filed. Remove a
workaround when its issue is closed and the pinned compiler has the fix.

| Gap | What we do | Filed |
|---|---|---|
| `velt fmt` can wrap `x = unsafe { f(…) }` so that `unsafe` is no longer right after its `// SAFETY:` comment; the file then doesn't compile. | Keep the call on one line. | velt #5559 |
| `writeFile` takes no bytes. | `openWrite`, `writeBytes`, `close`. | velt #5560 |
| `velt/test` has no `toBeCloseTo`. | A `near()` helper in the tests. | velt #5561 |
| `["a" as const, "b" as const]` is `string[]`. | `["a", "b"] as T[]`. | velt #5562 |
| An arrow function that spreads a module-level constant and sets a string-union field crashes the compiler. | Write the fields out, or use a `function`. | velt #5565 |
| `const [x, y] = c ? [a, b] : [b, a]` is slow with Cranelift (3 times), not with LLVM. | Choose each value by itself in hot code. | velt #5569 |
| An optional field read through `P & { x?: T }` in a generic function reads the wrong memory and crashes. | `P extends { x?: T }`. | velt #5570 |
| `{ ...props }` of a typed `Proxy` panics: "not supported yet (#823)". | Components name the props they pass on. | velt #823 |
| A `string[]` isn't converted to an array of a union in a module-level constant, not even inside an arrow there. | The JSX types take one array type, `Element[]`; map to JSX, not to strings. | velt #480 (comment) |
| `infer` in the parameter type of a function that a generic function returns crashes the compiler ("no impl of interface"). | A mapped type renames `__slots` to `slots` and `__exposed` to `ref` (core's `component.velt`). | velt #5588 |
| A local component used inside its own slot: "cannot move … already borrowed by this call". | Declare components in a module, not in a function. | velt #5589 |
| Giving an object without a type (`const box = { width: 3.0 }`) as a prop of an object type `T` stops every `{ ...t }` of a `T` in the program from compiling. | Our packages never spread a type an app can pass. Apps write the type: `const box: Style`. | velt #4730 |
| A package can't ship a prebuilt library. | wgpu is opened with `dlopen`. | velt #2473 |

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
- `{ ...style }` of a `Style` constant doesn't compile in some programs that also pass an untyped object as a
  `Style` ("which a cast in this program makes a view of another object"). Constants say `: Style`.

By design, and met with a `Proxy`: an object passed as a narrower or an all-optional type (`{ width: 3.0 }` as
a `Style`) is a copy, so a program that also writes a field through `any`, or lists an `any`'s keys, is refused
wherever such a copy is made of an object still in use. That is every program with a constant style, and SignalX
keeps `props` one object by writing its fields. So `props` is a typed `Proxy` whose `get` reads the newest object
the parent gave: nothing is written through `any`, and a typed `Proxy` in the program makes such copies views.
Where names are needed, `Object.keys(p as Record<string, any>)` is allowed.
- An error thrown by a function called through `any` can end the program ("Uncaught Error") although a `try` stands
  right around the call. Whether it does is decided for the whole program: when any code in it can't take an `any`
  as an error, the compiler starts over with such calls as calls that never throw (`VELT_SEMA_TIMINGS=1` prints
  "any_calls started over without the flag"). So core never calls an app's function through `any`: it casts it
  back to the very type it was given as, by one alias (`Told` in `ref.velt`); the same type written out a second
  time is another type here.
  An error can't leave a proxy's `get` or `set` at all: a wrong `model` tells the component's `errorScope` itself.
- An element's `ref` takes a `ref()` only, a component's a function too. SignalX takes both on both. Attribute
  values are one union, and that can hold one function type (`Fn`): `(element: UiElement | null) => void` beside it
  is refused ("not assignable to `JSX.AttrValue`").

**Wish: a typed array that is a `Proxy`.** An object type's value may be one, an array type's may not: `p as number[]`
of `new Proxy([1, 2] as any, {})` panics ("the value is not a number[] (it is an object)"), `any[]` too. So an array in
an object signal is a real one, and what is done to it is found by comparing (reactive's `object.velt`). That costs a
copy and a comparison of each array that a handler or effect was given, per flush (0.2 ms for 10,000 items), and
leaves two cases in which nobody is told:
- an array read before an `await` and changed after it, in an async function that nothing of ours called: in
  handlers, `onCreated`, `onMounted`, `onUpdated` and the loads of `useData` it is found, however long they take;
- one changed inside a render: `state.list.sort()` there needs a copy first, `[...state.list].sort()`. To find it,
  every render would have to compare what it reads.

(A plain object kept in a variable after it was put in the state, and changed through that variable, tells nobody
either. That is no gap: SignalX's proxy doesn't see it, too. Read it from the state.)

With typed array proxies all of `Shot`, `Watch` and `look` there would go, and `signal([1, 2])` could be the array
itself, as in SignalX; here it is `.value`.

**Wish: JSX values without arrays.** Counted with a breakpoint on the heap's `heapAlloc`, for elements made again in a
render: `<view />` 3 allocations (the arrays of names, values and children), with one attribute 5, with an inline style
or handler 6, `<text>{n}</text>` 5; a component's tag 1, its props. Our nodes are in tables that are used again, so
these are nearly all that a render allocates. What would do away with them: a provider that is called without arrays,
`open(tag, key)`, `attribute(name, value)` for each and `close()`, or that is lent the arrays (it only reads them).

By design, not gaps: `declare c` functions aren't generic (a declaration per type with a `$suffix`), there
is no cycle collector (tables of indices, owned scopes, leak tests), and a hot swap doesn't run a
component's setup again (E11 mounts it again).
