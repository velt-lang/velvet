// web (internal), a test's page: a component as a package of components has it, which loads.

import { component } from "velvet/core";
import { say } from "./said";

export const Books = component(({ useData }) => {
  const books = useData("books", async () => ["Kindred"]);
  say(books.state);
  return () => <p>{books.state}</p>;
});
