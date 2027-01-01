// common: an app with a router, for the size of its script (page.mjs): two pages in a layout, one that loads, and links.

import { component } from "velvet";
import { layout, number, page, pages, route } from "velvet/router";
import type { LayoutProps, PageProps } from "velvet/router";
import { Link, RouterProvider } from "velvet/web/router";

const home = route("/");
const book = route("/books/:id", { query: { page: number(1) } });
const Shell = component<LayoutProps>(({ slots }) => () => (
  <main><Link to={home.to()}>Home</Link><Link to={book.to({ id: "7" })}>Seven</Link>{slots.default?.()}</main>
));
const Home = component(() => () => <h1>Home</h1>);
const Book = component<PageProps<typeof book>>(({ props, useData }) => {
  const found = useData(() => `book-${props.params.id}`, async () => "Kindred");
  return () => <h1>{found.value ?? "…"} {props.query.page}</h1>;
});
const all = pages([layout(Shell, [page(home, Home, { title: "Home" }), page(book, Book, { title: "A book" })])]);

export const App = component(() => () => <RouterProvider pages={all} />);
