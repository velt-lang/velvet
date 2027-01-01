// Common app: what comes late has in it something whose data comes later still. It is asked for once, by whoever wrote the first.

import { component } from "velvet";
import { ask } from "./outside";

const Notes = component<{ of: string }>(({ props, useData }) => {
  const notes = useData(() => `notes-${props.of}`, () => ask(`notes-${props.of}`), { late: true });
  return () => <i>{notes.match({ pending: () => "Notes", error: (e) => e.message, ready: (v) => v })}</i>;
});

const Book = component<{ id: string }>(({ props, useData }) => {
  const book = useData(() => `book-${props.id}`, () => ask(`book-${props.id}`), { late: true });
  return () => <p>{book.match({ pending: () => "Book", ready: (v) => <b>{v} <Notes of={props.id} /></b> })}</p>;
});

export const App = component(() => () => <main><Book id="one" /><Book id="two" /></main>);
