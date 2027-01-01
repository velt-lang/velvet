// common: the app of called.tsx with its server's functions written into it, for the size of its script (page.mjs): the same list, change and error. What the
// other weighs more is what a page pays for calling: the call, the reader of an answer and the errors.

import { component } from "velvet";
import { refreshLoads } from "velvet/core";

class Refused extends Error {}
const shelf = ["Kindred"];
const books = {
  all: async (): Promise<string[]> => [...shelf],
  add: async (book: { title: string }): Promise<number> => {
    if (shelf.includes(book.title)) {
      throw new Refused("We have this one already.");
    }
    // (Changed first, as a server has it: whoever asks anew at once sees the new shelf.)
    const number = shelf.push(book.title);
    refreshLoads(["books"]);
    return number;
  },
};

export const App = component(({ signal, useData }) => {
  const all = useData(() => "books", () => books.all());
  const said = signal("");
  const add = async (): Promise<void> => {
    try {
      said.value = `number ${await books.add({ title: "Emma" })}`;
    } catch (e) {
      said.value = e instanceof Refused ? e.message : "no answer";
    }
  };
  return () => <main><p>{all.value?.join(", ") ?? "…"}</p><p>{said.value}</p><button onClick={add}>Add</button></main>;
});
