// Common app: two components want the same data at one time: it is asked for once, and both have the answer.

import { component } from "velvet";
import { ask } from "./outside";

const Book = component<{ id: string }>(({ props, useData }) => {
  const book = useData(() => "kindred", () => ask("kindred"), { late: true });
  return () => (
    <p>
      {book.match({ pending: () => "Loading", error: (e) => e.message, ready: (v) => v })}
      <button id={props.id} onClick={() => book.refresh()}>Again</button>
    </p>
  );
});

export const App = component(({ signal }) => {
  const first = signal(true);
  const third = signal(false);
  return () => (
    <main>
      {first.value && <Book id="one" />}
      <Book id="two" />
      {third.value && <Book id="three" />}
      <button id="close" onClick={() => { first.value = false; }}>Close</button>
      <button id="more" onClick={() => { third.value = true; }}>More</button>
    </main>
  );
});
