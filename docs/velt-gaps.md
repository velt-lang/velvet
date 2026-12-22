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
| A package can't ship a prebuilt library. | wgpu is opened with `dlopen`. | velt #2473 |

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

By design, not gaps: `declare c` functions aren't generic (a declaration per type with a `$suffix`), there
is no cycle collector (tables of indices, owned scopes, leak tests), and a hot swap doesn't run a
component's setup again (E11 mounts it again).
