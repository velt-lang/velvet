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
| an effect | `effect`: a node of the kind EFFECT, run after the frame's, in the order they were told | `effect`: a TURN with its depth, parents first; one without end is stopped alone |
| the flush | `flush()` says how many ran, `batch`, `onSchedule` | `flush()`, `clock` |

Both sets work on one graph already, so nothing here changes what a program can do. It is a matter of one code for one thing, and of what an app's file may be given.

## The steps, each a pull request, green and counted by itself

1. **`signal`.** `src/signal.velt` keeps `signal(value)` as one line over the framework's `signal(value, live)`: one `SignalOf`, one question. No change for anybody.
2. **`untrack` and `onCleanup`.** One function each, the framework's. The old `onCleanup` keeps its error where nothing owns it, as a check before the call: a window's app
   that forgets an owner is told so today, and stays told.
3. **`Owner` and `scope`.** The old `Owner` and `Scope` hold one of the framework's and add what they promise more: `run<T>` with its value and its error after the end,
   `dispose()` that tells the owner around it. One class that knows the graph's numbers, the framework's.
4. **`effect`: only if it costs nothing and changes no order.** A window's effect as a TURN runs parents first, before the old effects, and is stopped alone when it
   never ends. That is the better promise, and it is the one `docs/framework/README.md` makes for every target. But apps and `velvet/native` are written against the
   old order. So first a trial: the old `effect` made a TURN, all of `velvet/native`, `velvet/kit` and `heapcount` run, the rows counted. Green and not dearer: it goes
   in, with the order said in the docs. Anything red or dearer: it stays two kinds under one name, and this page says which test or figure decided it.
5. **`flush`, `batch`, `onSchedule`** stay as they are: they are the window's clock, and the framework's `clock` is written over them already.

Not before step 1 the files of `src/frame` move: they are the package's form where they lie, and a move would only turn every pull request of the other lanes over.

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

`velvet/reactive` has one class of each name; the old names are functions of a few lines over `src/frame`; `velvet/native`, `velvet/kit` and the apps build without a
changed line; L2's page says what `effect` promises in a window.
