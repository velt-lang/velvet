// common: the app of called.tsx with its change as a form, for the size of its script (page.mjs): the same list and function, a field with a rule, what the
// server found wrong beside it, and sending once. What it weighs more than the other is what a page pays for one form.

import { component } from "velvet";
import { serverFn, serverForm, useForm } from "velvet/rpc";

const books = { all: serverFn<void, string[]>("books/all"), add: serverForm<{ title: string }, number>("books/add") };

export const App = component((c) => {
  const all = c.useData(() => "books", () => books.all());
  const adding = useForm(c, books.add, {
    first: { title: "" },
    rules: (book, issues) => {
      if (book.title.trim() === "") issues.wrong("title", "A book has a title.");
    },
  });
  return () => (
    <main>
      <p>{all.value?.join(", ") ?? "…"}</p>
      <form {...adding.form}>
        <input {...adding.field("title")} /> <span>{adding.shown("title") ?? ""}</span>
        <button disabled={adding.pending}>Add</button>
      </form>
      <p>{adding.done ? `number ${adding.result}` : adding.error?.message ?? ""}</p>
    </main>
  );
});
