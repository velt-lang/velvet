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

/** Who joins, in the common app `fields`: a field of every kind. */
export interface Joining {
  name: string;
  age: number;
  about: string;
  plan: string;
  country: string;
  news: boolean;
  likes: string[];
}

/** The forms of the common apps `send` and `fields`. */
export const forms = {
  /** The new book's number. */
  add: serverForm<NewBook, number>("send/add"),
  /** What the server took of each field, in one line. */
  join: serverForm<Joining, string>("send/join"),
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

export const joinRules: Rules<Joining> = (who, issues) => {
  if (who.name.trim() === "") {
    issues.wrong("name", "A name, please.");
  }
  if (who.age < 18) {
    issues.wrong("age", "Too young.");
  }
  if (who.country === "") {
    issues.wrong("country", "Which country?");
  }
  if (who.plan === "large" && who.likes.length === 0) {
    issues.wrong("likes", "The large plan comes with a drink.");
  }
};
