# E6: Reactive and JSX

**Folder:** `packages/reactive`, and in `packages/native`: `src/jsx-runtime.velt`, `src/component.velt`.
**Goal:** SignalX's way of writing, typed, without leaks. **The component model, and the tasks that
replace 1 to 6 below, are in `E6-components.md`.** **Done when:** lists of 1,000 rows update without leaks.

| Task | What | Test |
|---|---|---|
| 1 (a) Lists | `For` moves the fewest elements (longest increasing run), gives the index as a signal, an empty state. | Counted moves on shuffles |
| 2 (a) Choice | `Switch`/`Match`; `Show` that keeps what it hides. | State kept or ended |
| 3 (b) Components | Slots, context (`provide`, `inject`), `onMount`, refs to elements, props with defaults. | Each by a small component |
| 4 (b) Errors | A boundary shows something else when a setup or effect inside throws, and can try again. | A throwing child; no leak after |
| 5 (c) Async | A resource: loading, value, error; an old answer never replaces a newer one. | Answers in the wrong order |
| 6 (c) Stores | A signal of an object by field, lists changed in place. | Only what read the field runs |
| 7 (d) Speed | Mounting costs 5 ms for 1,000 rows of 4 elements (release, busy machine). Halve it. | `apps/bench` |
