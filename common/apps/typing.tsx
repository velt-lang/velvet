// Common app: a field inside a component whose data comes later: what is typed meanwhile stays when the data comes, and when it fails.

import { component } from "velvet";
import { ask } from "./outside";

const Search = component<{ of: string }>(({ props, signal, useData }) => {
  const typed = signal("");
  const found = useData(() => props.of, () => ask(props.of), { late: true });
  return () => (
    <section id={props.of}>
      <input id={`${props.of}-field`} model={() => typed.value} />
      <b>{found.match({ pending: () => "Loading", error: (e) => e.message, ready: (v) => v })}</b>
      <i>{typed.value}</i>
    </section>
  );
});

export const App = component(() => () => <main><Search of="books" /><Search of="films" /></main>);
