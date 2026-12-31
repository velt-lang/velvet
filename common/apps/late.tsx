// Common app: data that comes later, fails, is asked for again, and belongs to a key that changes.

import { component } from "velvet";
import { ask } from "./outside";
import { say } from "./said";

const Book = component<{ id: number }>(({ props, useData }) => {
  const book = useData(() => `book-${props.id}`, () => ask(`book-${props.id}`), { late: true });
  return () => (
    <section id="book">
      {book.match({
        pending: () => <p>Loading</p>,
        error: (e, retry) => (
          <p>
            {e.message}
            <button id="again" onClick={() => retry()}>Again</button>
          </p>
        ),
        ready: (title) => (
          <h2>
            {title}
            <button id="refresh" onClick={() => { void book.refresh(); }}>Refresh</button>
          </h2>
        ),
      })}
    </section>
  );
});

export const App = component(({ signal, onUnmounted }) => {
  const id = signal(1);
  const note = signal("");
  const open = signal(true);
  onUnmounted(() => say("gone"));
  return () => (
    <main>
      <input id="note" model={() => note.value} />
      <p id="noted">{note.value}</p>
      {open.value && <Book id={id.value} />}
      <button id="next" onClick={() => { id.value += 1; }}>Next</button>
      <button id="close" onClick={() => { open.value = false; }}>Close</button>
    </main>
  );
});
