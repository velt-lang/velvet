# velvet/heapcount

Counts what a program allocates, for tests of what must take no memory: a picture of an app that stands still, a step of a game.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add --dev velvet/heapcount
```

In `package.velt`: `allowNative: ["velvet/heapcount"]`, as Velt asks before it uses a package's C.

```ts
// tests/step.test.velt
import { expect, it } from "velt/test";
import { allocations } from "velvet/heapcount";

it("takes no memory", () => {
  const xs: f64[] = [1.0, 2.0, 3.0];
  const before = allocations();
  for (let i: i64 = 0; i < 1000; i++) {
    xs[i % 3] += 1.0;
  }
  expect(allocations() - before).toBe(0);
});
```

A program with this package in it takes its memory from the system instead of from Velt's own allocator. So it belongs in tests, never in what is shipped.
