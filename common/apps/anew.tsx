// Common app: a change, and then the data it concerns is asked for anew by its key: what is shown stays until the new answer is there.

import { component } from "velvet";
import { refreshLoads } from "velvet/core";
import { ask } from "./outside";
import { say } from "./said";

const List = component<{ of: string; id: number }>(({ props, useData }) => {
  const key = (): string => (props.id > 0 ? JSON.stringify([props.of, props.id]) : props.of);
  const data = useData(key, () => ask(props.of === "" ? "nobody" : props.id > 0 ? `${props.of}-${props.id}` : props.of), { late: true });
  return () => (
    <p>{props.of}: {data.match({ idle: () => "nothing", pending: () => "Loading", error: (e) => e.message, ready: (v) => v })}{data.state === "refreshing" && "…"}</p>
  );
});

export const App = component(({ signal }) => {
  const second = signal(true);
  // What a call of the app's server does: it is done when the change is, and nobody waits for the lists.
  const change = async (...keys: string[]): Promise<void> => {
    refreshLoads(keys);
    say("changed");
  };
  return () => (
    <main>
      <List of="books" id={0} />
      {second.value && <List of="books" id={7} />}
      <List of="bookshop" id={0} />
      <List of="" id={0} />
      <button id="books" onClick={() => change("books")}>Books</button>
      <button id="seven" onClick={() => change(JSON.stringify(["books", 7]))}>Seven</button>
      <button id="two" onClick={() => change("books", "bookshop", JSON.stringify(["books"]))}>Two</button>
      <button id="none" onClick={() => change("", "book", JSON.stringify(["books", 71]))}>None</button>
      <button id="close" onClick={() => { second.value = false; }}>Close</button>
    </main>
  );
});
