// The common apps' own: the functions of their server, one line for each, as every program has them: a page, a window and the server. Who answers
// them: ../server/answers.velt, which only the server's program has.

import { serverFn, serverForm } from "velvet/rpc";
import type { Rules } from "velvet/use";

export const calls = {
  books: serverFn<void, string[]>("calls/books"),
  /** The new book's number. */
  add: serverFn<{ title: string }, number>("calls/add"),
  broken: serverFn<void, string>("calls/broken"),
  mine: serverFn<void, string>("calls/mine"),
};

export interface NewBook {
  title: string;
  year: number;
}

/** The forms of the common app `send`. */
export const forms = {
  /** The new book's number. */
  add: serverForm<NewBook, number>("send/add"),
};

/** What the type can't say, written once: the page asks it while one types, the server asks it again. */
export const bookRules: Rules<NewBook> = (book, issues) => {
  if (book.title.trim() === "") {
    issues.wrong("title", "A book has a title.");
  }
  if (book.year > 2100) {
    issues.wrong("year", "That is a while from now.");
  }
};
