// common: an app that calls its server, for the size of its script (page.mjs): a list that a function gives, a change, and what an error says.

import { component } from "velvet";
import { serverFn, ServerFnError } from "velvet/rpc";

const books = { all: serverFn<void, string[]>("books/all"), add: serverFn<{ title: string }, number>("books/add") };

export const App = component(({ signal, useData }) => {
  const all = useData(() => "books", () => books.all());
  const said = signal("");
  const add = async (): Promise<void> => {
    try {
      said.value = `number ${await books.add({ title: "Emma" })}`;
    } catch (e) {
      said.value = e instanceof ServerFnError ? e.message : "no answer";
    }
  };
  return () => <main><p>{all.value?.join(", ") ?? "…"}</p><p>{said.value}</p><button onClick={add}>Add</button></main>;
});
