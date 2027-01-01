// Common app: fields in places whose data comes late, one with a second late place in it, for what is filled in before a page's script is there.

import { component } from "velvet";
import { ask } from "./outside";

const Notes = component(({ useData }) => {
  const notes = useData(() => "notes", () => ask("notes"), { late: true });
  return () => <i>{notes.value ?? "No notes yet"}</i>;
});

const Order = component(({ signal, useData }) => {
  const secret = signal("");
  const order = useData(() => "order", () => ask("order"), { late: true });
  return () => (
    <section id="order">
      <input id="secret" type="password" model={() => secret.value} />
      {order.state === "ready" && <b>{order.value} <Notes /></b>}
      <i>{secret.value.length}</i>
    </section>
  );
});

const Size = component(({ signal, useData }) => {
  const size = signal("s");
  const sizes = useData(() => "sizes", () => ask("sizes"), { late: true });
  return () => (
    <section id="sizes">
      <select id="size" model={() => size.value}>
        <option value="s">Small</option>
        <option value="l">Large</option>
      </select>
      <b>{sizes.value ?? "Loading"}</b>
      <i>{size.value}</i>
    </section>
  );
});

/** Nobody has been at anything in it: its data is shown at once. */
const Plain = component(({ useData }) => {
  const plain = useData(() => "plain", () => ask("plain"), { late: true });
  return () => <p>{plain.value ?? "Loading"}</p>;
});

export const App = component(() => () => <main><Size /><Order /><Plain /></main>);
