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
| An optional field read through `P & { x?: T }` in a generic function reads the wrong memory and crashes. | `P extends { x?: T }`. | Not yet: Velt wants memory faults reported privately, and the user decides how |
| A package can't ship a prebuilt library. | wgpu is opened with `dlopen`. | velt #2473 |

Not filed, because no small program shows it yet:

- One function with 400 of our components took LLVM more than 7 minutes. The same shape without our
  packages grows in step with its size. We keep pages to tens of components.
- Our JSX runtime failed to tell function types in a union apart; a small program does it fine. Worth
  another try, since it would replace the one wide type `Fn` (E6).

By design, not gaps: `declare c` functions aren't generic (a declaration per type with a `$suffix`), there
is no cycle collector (tables of indices, owned scopes, leak tests), and a hot swap doesn't run a
component's setup again (E11 mounts it again).
