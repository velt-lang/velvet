// shelf: the lines, for everybody: the server, its page and a window have this file. Types, lines and rules; nothing of a server.

import { serverFn, serverForm } from "velvet/rpc";
import type { Rules } from "velvet/use";

/** A book as everybody may see it. `mine`: it belongs to whoever asked. */
export interface Book {
  id: number;
  title: string;
  year: number;
  owner: string;
  /** Who has it now; null: it stands on its owner's shelf. */
  holder: string | null;
  mine: boolean;
}

export interface NewBook {
  title: string;
  year: number;
}

export interface SignIn {
  name: string;
  password: string;
}

/** Whom a book is lent to. */
export interface Loan {
  book: number;
  to: string;
}

export const people = {
  /** Its error is one sentence, whether the name is unknown or the password wrong. */
  signIn: serverForm<SignIn, void>("people/sign-in"),
  signOut: serverForm<void, void>("people/sign-out"),
};

export const books = {
  /** Those whose title has the filter's text in it; all for "". */
  all: serverFn<string, Book[]>("books/all"),
  add: serverForm<NewBook, Book>("books/add"),
  /** Only a book's owner lends it. */
  lend: serverForm<Loan, void>("books/lend"),
  /** Only who lent it takes it back. */
  back: serverForm<{ book: number }, void>("books/back"),
};

/** The longest title that is kept. */
export const LONGEST = 200;

/** What the type can't say, written once: a page asks it while one types, the server asks it again. */
export const bookRules: Rules<NewBook> = (book, issues) => {
  const title = book.title.trim();
  if (title === "") {
    issues.wrong("title", "A book has a title.");
  } else if (title.length > LONGEST) {
    issues.wrong("title", `A title has ${LONGEST} letters at most.`);
  }
  if (!Number.isInteger(book.year) || book.year < 1 || book.year > 2100) {
    issues.wrong("year", "A year from 1 to 2100.");
  }
};
