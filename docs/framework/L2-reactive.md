# L2: velvet/reactive

**Goal.** One package of signals for all targets. State belongs to whoever made it, a request or a window, and a server's signal is a plain field.

**Folder:** `packages/reactive`. **Uses** nothing. **Check:** `scripts/quick.sh reactive`.

## What is there

Two things side by side. The package as `velvet/native` uses it (`src/lib.velt` and beside it, 2,800 lines, 130 green tests): a graph in tables of numbers,
in one variable of the module. And `src/frame.velt` with `src/frame/`: the form that `velvet/core` and the targets were agreed on. All of it is written, and the
tests in `tests/frame.test.velt` are green. **The tests are right:** the page's signals pass the same file (`common/page/signals.mjs`), so when one seems wrong, look
at `packages/reactive/browser/signal.ts` first.

**One graph for both, and one kind of effect.** An effect is a node of the kind `TURN` in the same tables, and `flush` runs it: by its depth (`src/turns.velt`), before the
views, and after a view around it that waits. `effect` of `velvet/reactive`, which `velvet/native` gives on, is the frame's: **in a window too, effects run parents first,
those side by side in the order in which they read what changed, and one that never ends is stopped alone** (an error of the flush; the others and the views have their
turn, and it runs again when something it reads changes). So a window's view may read a signal of the frame, and a component of the core may stand in a window. Tests of the two
together: `tests/turns.velt`. A signal belongs to nobody, it lasts as long as something holds it; an effect ends with its owner, and so does a computed value, which
keeps its last value then. (So one that was made under a condition isn't worked out once the condition is gone. Made elsewhere, in a handler say, it lasts as long as
something holds it. On a page every one does, as nothing there has to be given back: one that is kept outside its maker may be worked out after the maker is gone. A
cleanup that reads one is told of what is there by then, on all of them: `common/apps/gone.tsx`.) A target
that keeps its components apart from the effect that renders, as the page does, makes that effect in an owner of its own inside the component's: so it runs after the
component's effects and before those of the components in it. A window's components are made in their render and stay, and an effect ends all that it made before it
runs again: so a window's render is a `View`, which reads the frame's signals too.

**What an app writes,** the same on every target: `signal(0)` and `signal([ … ])`, a `Map` or a `Set` have `.value`; `signal({ … })` and `signal(record)` give the object itself, and
`replace(state, next)` sets all of its fields at once and takes away what `next` hasn't (`src/replace.velt`; a server's program gets no proxy by it). For who comes from
SignalX: `state.$set(next)` is `replace(state, next)` here, and a list, a `Map` or a `Set` has `.value`. **A signal whose type is an interface wants an object literal or a
spread,** `signal<Named>({ ...person })`: of an object of a class that is given there, a window and a server take one copy of its own fields, so getters don't come along
and the object and the signal go apart; a page holds it as it is, in a `Signal`. Under its own type, `signal(new Person())`, it is in `.value` everywhere, and never copied.

## What to do

1. **`frame/graph.velt` over the tables that are there:** done.
2. **`frame/objects.velt`:** done, over the window's comparing (`object.velt`): Velt has no typed proxy of a list, so only the object that `signal({ … })` gives is a
   proxy. The promise is that a change is shown; that a reader of one field alone runs is the page's, not this one's. A program that doesn't take this file in has neither
   the proxy nor the comparing (`InPlace` in `src/tables.velt` is null there).
3. **The two become one** ([E41](../epics/E41-one-form.md)): `signal` and `effect` are done, each one line over the frame's; the old kind of effect and its row in
   the flush are gone. `src/frame` is the package's own form and the old names stay as thin functions over it. No app changes a line.
4. **Doors.** A server's program takes in `cells.velt` and nothing of the graph. Test it: build a page of the server and look for the graph's names in it.

**Common apps:** `counter`, `order`, `inplace`, `held`, `life`, `record`, `replace`, `shared`, `gone`.

**Budget:** a window with 10,000 rows, `heapcount` and the window tests may not get dearer in sum, by nothing at all, against today's `velvet/native`: that is for L1, L2 and the window's own lane together. Measure before each step.

## Traps

- The graph is tables of numbers, so that nothing in it refers to itself; keep it so.
- `untrack` is called on a server too (a model's `peek`), where nothing runs that could follow: it has to work there without a graph.
- A computed value that comes out the same must not run what reads it. So there are three states (clean, look first, dirty), and "look first" asks the
  sources in the order they were read, or a guard (`if (a.value) b.value`) reads what is gone.
- After an error the same value as before is news for whoever saw the error.
- What a parent's run ends in the same flush must not run.
- An effect asked for inside a flush, further out than the one that runs: it goes first.
