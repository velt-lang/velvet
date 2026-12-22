# Velt gaps

What we met in the compiler (main at `3187572aa8`), and what we do instead. Nothing here is reported
upstream; that is the user's call.

| Gap | What we do |
|---|---|
| Release builds with LLVM grow faster than the code: one codegen unit holds most of it (docs/spikes/RESULTS.md, S4). | Debug for work, `--release --backend cranelift` for speed checks, LLVM for shipping. |
| `velt fmt` can wrap `x = unsafe { f(…) }` so that `unsafe` is no longer right after its `// SAFETY:` comment; the file then doesn't compile. | Keep the call on one line. |
| A union can't hold two function types. | One wide type, `Fn`. |
| `declare c` functions can't be generic. | A declaration per type with a `$suffix`. |
| No cycle collector. | Tables of indices, owned scopes, leak tests. |
| A package can't ship a prebuilt library (velt #2473). | wgpu is opened with `dlopen`. |
| `velt/fs` has no one-call write of bytes. | `openWrite`, `writeBytes`, `close`. |
| A hot swap doesn't run a component's setup again, so an edited text isn't shown until a restart. | E11: mount changed components again. |
