# E6: the component model is SignalX's

**Decided 2026-12-22:** `<text>{count.value}</text>` updates, as in SignalX. We follow SignalX's
component model and its names; where this file and SignalX differ in the way something is written, ask.
SignalX's source is at https://github.com/signalxjs/core: `README.md`, `examples/`, `packages/runtime-core/src`
(`component-types.ts`, `component-lifecycle.ts`, `renderer.ts`, `scheduler.ts`, `error-scope.ts`,
`use-data.ts`, `di/`, `utils/slots.ts`).

```tsx
type TodoProps = { todo: Todo; onDone: (id: i64) => void };

export const TodoRow = component<TodoProps>(({ props, signal, onUnmounted }) => {
  const over = signal(false);                       // setup: runs once
  return () => (                                    // render: runs again when something it read changes
    <view style={{ background: over.value ? t.raised : t.surface }} onHover={(e) => { over.value = e.inside; }}>
      <text>{props.todo.title}</text>
      {props.todo.done && <text>done</text>}
      <Button onPress={() => props.onDone(props.todo.id)}>Done</Button>
    </view>
  );
});

export const Todos = component(({ signal }) => {
  const todos = signal<Todo[]>([]);
  return () => (
    <view>
      {todos.value.length === 0 ? <text>Nothing to do</text> : <text>{todos.value.length} left</text>}
      {todos.value.map((t) => <TodoRow key={t.id} todo={t} onDone={done} />)}
    </view>
  );
});
```

## Rules

1. **Setup once, render again.** Setup returns the render function. It runs in an effect of the component's
   own: only the component that read a changed signal renders again, parents before children, once per frame.
2. **JSX describes, it doesn't build.** `jsx()` and `jsxComponent()` in a render give light nodes, which are
   compared with those of the render before; elements are made, changed, moved and freed from that. Nodes
   live in tables that are used again from render to render, not one object each. Children given to a
   component are such nodes, so nothing exists before it is shown, context is right, and showing them
   twice or not at all is harmless.
   A style is an object of 2 KB, made, compared field by field and freed for each `style={{ … }}` that a render meets.
   For `<view>` and `<text>`, one that never changes is a constant beside the component, `const ROW: Style = { … }` and
   `style={ROW}`: the same object needs no look. 1,000 rows of two styles rendered again take 5.6 ms with them written in
   the row, 1.7 ms as constants. A style that changes in place is one in the state: `style={state.box}` and
   `state.box.width = 60.0`. Give that object itself: in `{ ...state.box }` what changes inside its border or shadow isn't
   seen. Nor is a constant that is changed so, as nobody follows it: give another object. And a tag that goes from a constant to
   a style in the state that says the same at that moment doesn't follow it, until it is given one that says something else.
3. **Who is the same:** same place among its siblings (or same `key`), and same tag or component. Then the
   element or component stays, with its state; else the old one ends and a new one starts. Keyed lists move
   the fewest elements. `null`, `undefined`, `false` and `true` show nothing but keep their place, so
   `{open && <Panel />}` never shifts its siblings.
4. **Props stay one object.** Setup may take `props` once; a parent's new render writes the changed fields into
   that object (`any` access by key: 62 ns for a small one; `Object.assign` on a type parameter is velt
   #5419) and the component renders again only if a field differs. A new function in an `on…` prop is
   written but is no reason to render: `onPress={() => props.onPress?.()}` calls the newest. Only a render
   that passes it on, `onPress={props.onPress}`, runs again for it, as in SignalX. `<Inner {...props} />` passes on
   all that the component is given now, and hears when that is more or less. What stands between its tags isn't among
   them, nor are its `slots` and `ref`: give those on by themselves, `<Inner {...props}>{slots.default?.()}</Inner>`.
   What a prop holds may be changed in place, `user.name = "Ada"`, and is still seen: so in each turn every object, array and
   `Map` in the props of all components is compared with what it was, five blocks for an object of three fields, twice in a
   picture. **What goes to many rows is a struct or an object of a class.** A struct can't change, it is another one then, and
   isn't looked at (an array in it is); an object of a class keeps its own state, in signals. A literal, `{ from, to }` of a
   `type`, is fine for one or two.
5. **Slots:** what stands between a component's tags is `slots.default?.()`; named ones and ones with a value
   are given with `slots={{ row: (n) => … }}`. An absent one is `undefined`.
6. **Names are SignalX's:** `component(setup, { name })`, `signal` in the context and imported, `onMounted`,
   `onUnmounted`, `onCreated`, `onUpdated`, `ref`, `expose`, `defineInjectable`, `defineProvide`, `errorScope`,
   `useData`, `useAction`. `onMounted` runs after the first layout, when sizes are known, and before the frame shows; one
   that shows new components of its own kind again and again is an error after 100 rounds. A `ref` that
   another component took is that one's: the first doesn't clear it when it ends. A function as `ref` is told
   null then, after it was told of the other.
   `useData`'s key is a text or two to four parts, `useData(() => ["user", props.id], ([, id]) => fetchUser(id))`, each of
   them a text, a number, `true` or `false`, or nothing. Different from SignalX: there may be any number of parts there, also
   objects and lists; no key yet is `ready ? ["user", id] : null` here, as Velt finds no parts in `ready && ["user", id]`;
   and the `error` arm of `match` is given `(error, retry, stale)`, where SignalX has `(error, { retry, value })`.
   Not SignalX's: `background(fn)` around the function of a `useAction` runs it on another thread. It is a function and
   no option because the compiler refuses by where a closure may go, whatever an option says at run time: so it
   refuses those that would change a copy, and only those. A run there is asked to stop (`signal`) once its answer
   is worthless; an action on the first thread never is, as in SignalX.
7. **Not in SignalX, so not here:** `For`, `Show`, `Switch`, `Boundary`, `resource`, function children as live
   values. Lists are `map` with `key`, choices are `?:` and `&&`.
8. **Errors** in setup, render, effects and handlers go to the nearest `errorScope`; what a failed render had
   begun leaves nothing behind.
9. **Later than in SignalX:** there, effects and renders run before `count.value++` returns (at the end of a
   `batch`); here once after the handler, before the next event or frame, because objects change without
   telling and a row must not render before the list that drops it. What a handler needs at once is a
   `computed`, always up to date when read, or a function it calls itself, as the effect does.

**Handlers that only a screen reader's asks call** (E10, section 5), on any `<view>`: `onSetValue` (the number is `e.value`, never
beyond `min` and `max`), `onToggle` (what is `expanded` is to be closed, or opened; it isn't called when it is so already) and
`actions={[{ label, onPress }]}`. A component of one's own that is written for keys and presses needs none of them, unless a number is
set at once or its rows open by keys alone.

## Steps, one commit or more each

| Step | What | Test |
|---|---|---|
| 1 | Rules 1 to 4, and `apps/hello`, `apps/bench`, `packages/testkit` and all tests written this way | Random changes: the live tree equals one built from nothing; counts of renders and of touched elements |
| 2 | Slots, lifecycle, `ref`, `expose`, context | Each by a small component |
| 3 | `errorScope`, `useData`, `useAction`, `background` | Throwing at every place; answers in the wrong order |
| 4 | Object signals: `signal({ count: 0 })`, read and written as `state.count`, deep, typed as the object. Try `Proxy` first; measure a read. If it can't be typed or is slow, report what Velt would need | `state.list.push(x)`, `state.a.b++`, only readers of that field render |
| 5 | `use:show`, and `model={() => state.name}` if step 4 allows | |

## Budget (release, quiet moment, `apps/bench`)

| | Before | Allowed |
|---|---|---|
| Mount 1,000 rows of 4 elements, each a component | 5.0 ms | 8 ms |
| One signal, one text, in a small component | 0.004 ms | 0.02 ms |
| Render a list of 1,000 unchanged row components again | | 1 ms |

No node may cost an allocation on a render that changes nothing, if Velt allows it. Every step has its leak
test: `liveNodes()` and `elements.tree.live` back where they started.
