# E40: one class Signal

A program has one `Signal`, one `Computed` and one `signal()`, whoever it is shown by. Today a window has two of each: `velvet/reactive`'s, which an app imports, and the
framework's (`velvet/reactive/frame`), which a component of the core and a store get. They look the same and aren't: a signal of the one that is
given to a prop typed with the other is refused. The lane: [L2](../framework/L2-reactive.md).

## What it is afterwards

- **The framework's class is the one.** `velvet/reactive` exports it under the names that are there, so no app changes an import. It holds a number in the graph where the
  window's holds an object of its own, so each signal of a window takes one thing less from memory. A trial with both classes made one: all tests of `velvet/reactive`
  are green, and a window gets cheaper, not dearer.
- **What a window's signal does more comes by one hook** (`InPlace` in `src/tables.velt`), which is null in a program that doesn't change objects in place: what is given to
  a render is followed with all that is in it. Numbers, texts and booleans never ask: the type decides that when compiling.
- **A server pays nothing.** Its signal stays a plain field; `scripts/server-needs.pl` stays as it is.

## What changes for who writes an app

| | today | afterwards, everywhere |
|---|---|---|
| a signal of `velvet/core`, for a prop `Signal<T>` of `velvet/native` | refused | taken |
| `signal(record)`, a `Record<string, T>` | a window and a page give the record itself, the framework's Velt half a `Signal` around it | the record itself |
| all fields of an object at once | `state.$set(next)`, in a window alone | `replace(state, next)` |
| `signal([ … ])` | a `Signal`, `.value` | the same |
| a list in a `Signal` that is changed in place, `rows.value.push(x)` | shown by a window, not by a page | shown |
| `computed` made in an owner | a window's ends with its owner, the framework's lasts as long as it is held | ends with its owner; where there is none it lasts as long as it is held |

**`computed` keeps the window's promise,** as an app may count on it: made under a condition, `if (user.value !== null) { name = computed(() => user.value!.name); }` in an
effect, it is never worked out while that effect waits to run again. One that only lasts as long as it is held would read what is gone; the trial showed it.

**In a cleanup or `onUnmounted`** a computed value is worked out from what is there then, in every target, today and afterwards: one that reads what is gone has to take that
into account.

## Decided

1. **`replace(state, next)` in every target,** from `velvet/reactive` and given on by `velvet`: it sets every field and takes away what isn't there any more. `$set` goes, in a window
   too; no app and no package of ours calls it. A plain object of a server has no such function, and Velt's objects have a fixed form: each `signal({ … })` of a request would be copied
   into another object with a function in it that holds that object in turn, and `$set` stood among its keys. So one word for all, that costs nothing.
2. **Lists, Maps and Sets stay in a `Signal`,** `.value`, in every target.
3. **A page follows a list in a `Signal` that is changed in place,** as a window does: one file has to behave the same. That is the page's lane, and its script may not grow past
   its budget; if it would, it stands in a file that only a page with such a list takes in. A common app shows it on all targets.

For who comes from SignalX, a line in the docs: `state.$set(next)` is `replace(state, next)` here, and a list, a `Map` or a `Set` has `.value`.

## How others do it

| | one value | an object | all of it replaced |
|---|---|---|---|
| [SignalX](https://github.com/signalxjs/core) (`packages/reactivity/src/signal.ts`) | `signal(0).value` | itself, followed at any depth; **lists and Maps too** | `state.$set(next)` |
| [Vue](https://vuejs.org/guide/essentials/reactivity-fundamentals.html) | `ref(0).value` | `reactive({})` itself, or `ref({}).value` | `Object.assign`, or the `ref`'s `.value` |
| [Solid](https://docs.solidjs.com/reference/store-utilities/reconcile) | `count()` | a store, changed by its own setter | `setStore(reconcile(next))`: a function beside the object |
| [MobX](https://mobx.js.org/observable-state.html) | `observable.box` | itself | field by field |
| [Preact signals](https://preactjs.com/guide/v10/signals/) | `signal(0).value` | `.value` alone: what is in it isn't followed | `.value = next` |

We take SignalX's: an object is itself, a value has `.value`. **Where we differ from it:** a list, a `Map` and a `Set` stand in a `Signal`, as Velt has no typed proxy of them; so
there is no `$set` of a list, its `.value` is set. In SignalX an effect runs within the line that changes what it read, here after the handler. `$set` there tells each field
in one turn; ours does too.

## The steps, each a pull request of its own, green by itself

Not before the window shows components of the core and the two changes of `useData` are in: they touch the same lines.

1. **Tests first (done).** Common apps, on the server, the page and the window: `shared` (a store's signal and a component's own, each given to the same component), and `record` (a `Record`
   as state: a name comes, changes, goes; its keys walked), which doesn't compile in the framework's Velt half before step 2 and comes with it. `shared` is green in a window
   already, as an app there has one import and so one class. What is refused today is a file with `velvet/core`'s signal beside one with `velvet/native`'s: a test in the window's package.
2. **`signal(record)`** (done) gives the record itself in the framework's half: its type and `isLiteral` in `frame/cells.velt`; the types' promises in `common/types`.
3. **One `Signal` (done):** the hook hands out what is held, `src/signal.velt` keeps `signal()` alone. `Dep` stays for the fields of objects.
4. **One `Computed` (done),** with the window's promise: it ends with what it was made in, and keeps its last value (`docs/framework/L2-reactive.md` says what a page does). The hook
   for objects is told where the work on a value begins and ends, and puts no second function around it. What makes a value is with the graph alone, never with the
   `Computed`: an object that holds a value made from itself would never go. Cheaper to make, to read and to keep up to date than the window's was.
5. **`replace` (done),** in a file that knows nothing of who follows (`src/replace.velt`; the page's is `packages/reactive/browser/replace.ts`, which a script that doesn't call it leaves out), with its tests and the
   common app `replace`; `$set` is gone. Left: the old names as thin functions, `src/frame` being the package's form (step 3 of L2's page).

**What it may cost:** a window nothing in sum, in instructions, in what is taken from memory and in what stays there: 10,000 rows as plain tags and as components, and `heapcount`.
`heapcount` has limits that are to be lowered with step 3, as controls take less. A list's own comparer is made for a list that is new to the graph alone, by a function that
holds nothing, so a read of a list that is known makes none.

**How we know it is done:** the two common apps are green on all three; a window's program has one class of that name; `velvet/native`, `velvet/kit` and the apps build without a
changed line.
