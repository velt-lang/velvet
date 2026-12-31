# L2: velvet/reactive

**Goal.** One package of signals for all targets. State belongs to whoever made it, a request or a window, and a server's signal is a plain field.

**Folder:** `packages/reactive`. **Uses** nothing. **Check:** `scripts/quick.sh reactive`.

## What is there

Two things side by side. The package as `velvet/native` uses it (`src/lib.velt` and beside it, 2,800 lines, 130 green tests): a graph in tables of numbers,
in one variable of the module. And `src/frame.velt` with `src/frame/`: the form that `velvet/core` and the targets were agreed on. There `cells.velt` is
written; `graph.velt` and `objects.velt` are stubs, and `tests/frame.test.velt` has 18 tests, 17 of them red. **The tests are right:** the page's signals pass the
same file (`common/page/signals.mjs`), so when one seems wrong, look at `packages/web/browser/signal.ts` first.

## What to do

1. **`frame/graph.velt` over the tables that are there:** `owner`, `root`, `effect`, `onCleanup`, `untrack`, `clock`, `flush`, and the four functions for `cells.velt`.
   The tables know most of it already; new are turns by depth (parents first, a component's effects before its render), an effect that its own writes don't run
   again, the clock that is given, and the end: further in first, then effects' cleanups, then the others, the last first.
2. **`frame/objects.velt`:** who reads a field hears of it. A window compares objects instead (`object.velt`) and may go on doing so: the promise is that a
   change is shown. A `Map` and a `Set` count as lists do; an object of a class is held as it is.
3. **The two become one.** `velvet/native` moves to the frame's functions with the lane for the native target; then `src/frame` is the package's own form and the
   old names stay as thin functions over it. No app changes a line.
4. **Doors.** A server's program takes in `cells.velt` and nothing of the graph. Test it: build a page of the server and look for the graph's names in it.

**Common apps:** `counter`, `order`, `inplace`, `held`, `life`.

**Budget:** a window with 10,000 rows, `heapcount` and the window tests may not get dearer in sum, by nothing at all, against today's `velvet/native`: that is for L1, L2 and the window's own lane together. Measure before each step.

## Traps

- The graph is tables of numbers, so that nothing in it refers to itself; keep it so.
- `untrack` is called on a server too (a model's `peek`), where nothing runs that could follow: it has to work there without a graph.
- A computed value that comes out the same must not run what reads it. So there are three states (clean, look first, dirty), and "look first" asks the
  sources in the order they were read, or a guard (`if (a.value) b.value`) reads what is gone.
- After an error the same value as before is news for whoever saw the error.
- What a parent's run ends in the same flush must not run.
- An effect asked for inside a flush, further out than the one that runs: it goes first.
