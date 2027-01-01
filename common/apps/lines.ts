// The common apps' own: the functions of their server, one line for each, as every program has them: a page, a window and the server. Who answers
// them: ../server/answers.velt, which only the server's program has.

import { serverFn } from "velvet/rpc";

export const calls = {
  books: serverFn<void, string[]>("calls/books"),
  /** The new book's number. */
  add: serverFn<{ title: string }, number>("calls/add"),
  broken: serverFn<void, string>("calls/broken"),
  mine: serverFn<void, string>("calls/mine"),
};
