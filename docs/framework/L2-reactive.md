# L2: velvet/reactive

**Goal.** One package of signals for all targets. State belongs to whoever made it, a request or a window, and a server's signal is a plain field.

**Folder:** `packages/reactive`. **Uses** nothing. **Check:** `scripts/quick.sh reactive`.

## What is there

Two things side by side. The package as `velvet/native` uses it (`src/lib.velt` and beside it, 2,800 lines, 130 green tests): a graph in tables of numbers,
in one variable of the module. And `src/frame.velt` with `src/frame/`: the form that `velvet/core` and the targets were agreed on. All of it is written, and the
tests in `tests/frame.test.velt` are green. **The tests are right:** the page's signals pass the same file (`common/page/signals.mjs`), so when one seems wrong, look
at `packages/web/browser/signal.ts` first.

**One graph for both.** An effect of the frame is one more kind of node (`TURN`) in the same tables, and `flush` runs it: by its depth (`src/turns.velt`), before the
views, and after a view around it that waits. So a window's view may read a signal of the frame, and a component of the core may stand in a window. Tests of the two
together: `tests/turns.velt`. A signal belongs to nobody, it lasts as long as something holds it; an effect ends with its owner, and so does a computed value, which
keeps its last value then. (So one that was made under a condition isn't worked out once the condition is gone. Made elsewhere, in a handler say, it lasts as long as
something holds it. On a page every one does, as nothing there has to be given back: one that is kept outside its maker may be worked out after the maker is gone. A
cleanup that reads one is told of what is there by then, on all of them: `common/apps/gone.tsx`.) A target
that keeps its components apart from the effect that renders, as the page does, makes that effect in an owner of its own inside the component's: so it runs after the
component's effects and before those of the components in it. A window's components are made in their render and stay, and an effect ends all that it made before it
runs again: so a window's render is a `View`, which reads the frame's signals too.

## What to do

1. **`frame/graph.velt` over the tables that are there:** done.
2. **`frame/objects.velt`:** done, over the window's comparing (`object.velt`): Velt has no typed proxy of a list, so only the object that `signal({ … })` gives is a
   proxy. The promise is that a change is shown; that a reader of one field alone runs is the page's, not this one's. A program that doesn't take this file in has neither
   the proxy nor the comparing (`InPlace` in `src/tables.velt` is null there).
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
