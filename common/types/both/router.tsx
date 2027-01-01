import { component } from "velvet/core";
import { layout, page, pages, Place, route, router, RouterView, type LayoutProps, type PageProps } from "velvet/router";
import { Link, RouterProvider } from "velvet/web/router";
import { book, books, files, home, shelf } from "./routes";

const Home = component(() => () => <h1>Library</h1>);

const Books = component<PageProps<typeof books>>(({ props, inject }) => {
  const r = inject(router);
  const sorted = (sort: "title" | "year") => () => r.replace(books.to({ ...props.query, sort }));
  return () => (
    <section>
      <h1>Books, page {props.query.page}</h1>
      <button onClick={sorted("year")}>By year</button>
      <Link to={books.to({ page: props.query.page + 1 })} scroll={false}>Next</Link>
      <Link to={book.to({ shelf: "a", id: "7" }, { tab: "notes" }).at("end")} class="book">Kindred</Link>
    </section>
  );
});

const Book = component<PageProps<typeof book>>(({ props, inject, useData, signal }) => {
  const r = inject(router);
  const note = signal("");
  const found = useData(() => ["book", props.params.id], async () => ({ title: "Kindred" }));
  r.beforeLeave(() => note.value !== "", () => confirm("Leave without saving?"));
  return () => found.match({
    pending: () => <p>…</p>,
    ready: (b) => (b === null ? r.missing() : <article><h1>{b.title}</h1><textarea model={note} /></article>),
  });
});

const ShelfFrame = component<LayoutProps<typeof shelf>>(({ props, slots }) => () => (
  <section><h2>{props.params.shelf}</h2>{slots.default?.()}</section>
));
const Shell = component<LayoutProps>(({ slots }) => () => (
  <main>
    <nav><Link to={home.to()}>Library</Link><Link to={books.to()} within>Books</Link></nav>
    {slots.default?.()}
  </main>
));

export const table = pages([
  layout(Shell, [
    page(home, Home, { title: "Library" }),
    page(books, Books, { title: ({ query }) => `Books, page ${query.page}` }),
    layout(shelf, ShelfFrame, [
      page(book, Book, { beforeEnter: ({ params }) => (params.shelf === "closed" ? home.to() : null) }),
    ]),
    page(files, component<PageProps<typeof files>>(({ props }) => () => <p>{props.params.path}</p>)),
  ]),
], { missing: Home });

export const App = component(() => () => <RouterProvider pages={table} base="/shop"><RouterView /></RouterProvider>);

export const wrong = component(() => () => (
  <p>
    {/* @ts-expect-error: a text leads nowhere for sure */}
    <Link to="/books">Books</Link>
    {/* @ts-expect-error: the book's id is missing */}
    <Link to={book.to({ shelf: "a" })}>A book</Link>
    {/* @ts-expect-error: no such value after the ? */}
    <Link to={books.to({ pag: 2 })}>Two</Link>
    {/* @ts-expect-error: neither title nor year */}
    <Link to={books.to({ sort: "size" })}>By size</Link>
  </p>
));
// @ts-expect-error: five params
export const five = route("/:a/:b/:c/:d/:e").to({ a: "1", b: "2", c: "3", d: "4", e: "5" });
// @ts-expect-error: only a route makes a place
export const out1 = new Place("javascript:alert(1)");
// @ts-expect-error: and nothing that only looks like one is one
export const out2: Place = { href: "//elsewhere.example", at: () => home.to() };
// @ts-expect-error: the page of a book, for a route without one
export const other = page(books, Book);
