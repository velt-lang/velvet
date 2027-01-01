# E41: one form of velvet/reactive

`velvet/reactive` has one `Signal` and one `Computed` since [E40](E40-one-signal.md). What is left of the two forms is what owns and what runs: a window's program has two
classes `Owner`, two functions `effect`, `untrack`, `onCleanup` and `flush`, and `scope()` beside `owner()` and `root()`. This is step 3 of the lane's page
([L2](../framework/L2-reactive.md)): the framework's form (`src/frame`) is the package's own, and the old names are thin functions over it. Step 4, the doors, is at the end.

## What there is twice today

| | the old name, `velvet/reactive` (41 files of `velvet/native`, the apps) | the framework's, `velvet/reactive/frame` (`velvet/core`) |
|---|---|---|
| a signal | `signal(v)`: its own `SignalOf` and its own question whether `v` is a literal | `signal(v, follows)`: the same two, written once more |
| what is not followed | `untrack` of `ends.velt`: reads the graph | `untrack`: asks first whether anything was ever followed, so that a server never touches the graph |
| a cleanup | `onCleanup`: an error where nothing owns it | `onCleanup`: nothing happens where nothing would ever end it |
| an owner | `Owner`, `owner()`: `run<T>` gives a value, and throws once it has ended | `Owner`, `owner()`, `root()`: `within`, which runs also after the end, and `end()` |
| a scope | `scope()`, `ownScope()`: `run`, `dispose()`, `end()` gives the error | (an `Owner`) |
| an effect | `effect`: was a node of the kind EFFECT, run after the frame's, the last to read first; now the frame's (step 3) | `effect`: a TURN with its depth, parents first; one without end is stopped alone |
| the flush | `flush()` says how many ran, `batch`, `onSchedule` | `flush()`, `clock` |

Both sets work on one graph already, so nothing here changes what a program can do. It is a matter of one code for one thing, and of what an app's file may be given.

## What is one already, read in the code

Less is double than the table looks. Both sets are a few lines each over the same functions of the graph (`ends.velt`, `flush.velt`, `runs.velt`):

- the framework's `untrack` is the old one behind one question (was anything ever followed here), its `onCleanup` the old one behind another (does anything own
  this), its `flush` the old one without its count. They stay as they are: each question is what its target needs, and costs the other nothing.
- the two `effect` make a node by the same function (`effectOf` of the objects' hook) and run it by the same `execute`; they differ in the node's kind alone.
- the three classes (`Owner` and `Scope` of the old names, the framework's `Scope`) hold a number and its generation and call the same `within` and `dispose`.

## The steps, each a pull request, green and counted by itself

1. **`signal`.** `src/signal.velt` keeps `signal(value)` as one line over the framework's `signal(value, live)`: one `SignalOf`, one question whether a value is a
   literal. No change for anybody. This is the one place where the same thing is written twice.
2. **The classes stay three, and this page says why.** One class for all would need one `end()`: the old `Scope.end()` gives the error of a cleanup, the framework's
   tells it to the flush and gives nothing, and the framework's type is frozen. An old `Owner` that holds one of the framework's would be a block more for each
   `owner()` and `scope()` of a window, for no line less. What they share is shared already, as functions.
3. **`effect`: a decision, then a trial.** A window's effect as a TURN runs parents first, before the old effects, and is stopped alone when it never ends. That is
   what `docs/framework/README.md` promises every target. But apps and `velvet/native` are written against the old order. If the order is wanted: the old `effect`
   made a TURN, all of `velvet/native`, `velvet/kit` and `heapcount` run, the rows counted. Green and not dearer: it goes in, with the order said in the docs. Red or
   dearer: it stays two kinds, and this page says which test or figure decided it.
   **Done: one kind.** `velvet/native`, `velvet/kit`, the router, the window's common apps and the editor ran without a changed line. In `velvet/reactive`'s own
   tests eight lines changed, each judged: five only name the error (`flush: effects change each other without end`); where an effect pushes to a list that another
   shows, the one that shows runs once where it ran twice; and after an endless loop two things are different. A view beside the loop has its turn in the same
   flush, where the old kind parked the whole flush. And an effect beside the loop that ran as often as the loop did (100 times) is stopped with it: it shows the
   next change of what it reads, not the loop's last value. The old kind's row in the flush, its waves and what it parked are gone with their breaks.
4. **`flush`, `batch`, `onSchedule`** stay as they are: they are the window's clock, and the framework's `clock` is written over them already.

The files of `src/frame` don't move: they are the package's form where they lie, and a move would only turn every pull request of the other lanes over.

## The doors (step 4 of the lane's page)

L2's page wants a server's program to take in `cells.velt` and nothing of the graph. Today it does take it in: the program of the common apps for a server holds the
frame's `Scope`, `Owner`, a computed value's `Hold` and the graph's tables, as `velvet/core` imports `effect`, `root`, `untrack` and `onCleanup` by name. None of it
runs there (a server's signal is a plain field, and `untrack` asks before it touches the graph), so it costs bytes and no time. To keep it out, the core would reach
the graph as it reaches the following of objects: through what the target hands it (`Whose.follows`). That is a change in `velvet/core` and each target, for the size
of a server's program alone. **Proposed: not for 0.7.0.** What comes now is the test that says how it is: `scripts/server-needs.pl` names the files of the graph that a
server takes in, as a list that may only get shorter.

## What it may cost

A window nothing in sum, as for E40: 10,000 rows in their four ways, `heapcount`, the size of an app, each step against the one before on one machine and day.
A page's script doesn't change: it has its own half. A server: nothing.

## How we know it is done

`signal` is written once; a window's `effect` runs in the order that every target promises, or this page says what decided against it; `velvet/native`, `velvet/kit` and the apps build without a
changed line; L2's page says what `effect` promises in a window.
