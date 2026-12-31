// An app's routes: one file without tags, for its page, its server, its window and its phone, and for both checkers.
import { number, oneOf, route, text } from "velvet/router";

export const home = route("/");
export const books = route("/books", {
  query: { q: text(), page: number(1), sort: oneOf<"title" | "year">("title", "year") },
});
export const shelf = route("/shelves/:shelf");
export const book = route("/shelves/:shelf/books/:id", { query: { tab: text("about") } });
export const files = route("/files/:path*");
export const oldBook = route("/b/:number");
