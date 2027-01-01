// How the router keeps a table, a line of it, a route's query and a place is its own: an app that read it would have to change with it.
import { component } from "velvet/core";
import { page, pages, route } from "velvet/router";

const books = route("/books");
const line = page(books, component(() => () => <p>books</p>));
const all = pages([line]);

export const read = [
  // @ts-expect-error: the line
  line.route,
  // @ts-expect-error: its table
  all.table,
  // @ts-expect-error: and its options
  all.options,
  // @ts-expect-error: the fields of the query
  books.query,
  // @ts-expect-error: the path of a place
  books.to().path,
];
