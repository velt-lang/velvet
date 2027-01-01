// shelf: its two pages, for the server and for a page's script alike: signing in, and the shelf with its forms. Every form here is sent by the browser itself
// when no script is there, and answered the same way.

import { useForm } from "velvet/rpc";
import { component } from "velvet/web";
import { bookRules, books, people } from "./lines";
import type { Book } from "./lines";

/**
 * `useForm` is handed the two pieces of this component that a form uses: `signal`, which keeps what is typed, and `inject`, by which it finds what the server
 * said of a form that it wrote again.
 * What is wrong stands beside its field, in the same line: below it, it would move the button away from under the mouse that is pressing it.
 */
export const SignInPage = component(({ signal, inject }) => {
  const signing = useForm(people.signIn, { signal, inject }, { first: { name: "", password: "" } });
  return () => (
    <main>
      <h1>The shelf</h1>
      <form id="sign-in" {...signing.form}>
        <label>
          Name <input id="name" autocomplete="username" {...signing.field("name")} />
        </label>
        {/* `shown`: what is wrong with the field, but only once it was left or sending was tried. Nobody is told off while they type. */}
        <span id="name-wrong">{signing.shown("name") ?? ""}</span>
        <label>
          Password{" "}
          <input
            id="password"
            type="password"
            autocomplete="current-password"
            {...signing.field("password")}
          />
        </label>
        <span id="password-wrong">{signing.shown("password") ?? ""}</span>
        <button id="enter" type="submit" disabled={signing.pending}>
          Sign in
        </button>
      </form>
      <p id="sign-in-error">{signing.error?.message ?? ""}</p>
    </main>
  );
});

/**
 * One book of the list, with the form that its owner has for it.
 * These forms are written out, `action` and `method`, and don't spread `lending.form`: that is the form of the one `useForm` of the page, with its one set of
 * fields, and here are as many forms as books. Which book is meant goes along as a hidden field. What was wrong comes back by the line's name, to the page.
 */
const Row = component<{ book: Book }>(
  ({ props }) => () => (
    <li>
      <b>{props.book.title}</b> {props.book.year}, {props.book.owner}
      {props.book.holder !== null && <i> (with {props.book.holder})</i>}
      {props.book.mine &&
      props.book.holder === null && (
        <form action={books.lend.action} method="post">
          <input type="hidden" name="book" value={`${props.book.id}`} />
          <input name="to" placeholder="to whom" /> <button type="submit">Lend</button>
        </form>
      )}
      {props.book.mine &&
      props.book.holder !== null && (
        <form action={books.back.action} method="post">
          <input type="hidden" name="book" value={`${props.book.id}`} />{" "}
          <button type="submit">It is back</button>
        </form>
      )}
    </li>
  ),
);

/**
 * `who`: who is signed in. `filter`: the text in the address, `/?q=…`. `year`: this one, for a new book. The books it asks for itself, by the server's function
 * called in place: the server waits for them and writes them into the page, a page's script has them from there.
 */
export const ShelfPage = component<{ who: string; filter: string; year: number }>((
  { props, signal, inject, useData },
) => {
  const found = useData(() => ["books", props.filter], () => books.all(props.filter));
  const adding = useForm(
    books.add,
    { signal, inject },
    { first: { title: "", year: props.year }, rules: bookRules },
  );
  // (One for the page, not one for each book: what was wrong with a form is found by its line's name.)
  const lending = useForm(books.lend, { signal, inject });
  const returning = useForm(books.back, { signal, inject });
  return () => (
    <main>
      <h1>The shelf</h1>
      <form id="sign-out" action={people.signOut.action} method="post">
        <span id="who">{props.who}</span> <button type="submit">Sign out</button>
      </form>
      <form id="find" action="/" method="get">
        <input id="q" name="q" value={props.filter} /> <button type="submit">Find</button>
      </form>
      {/* `issue`: what is wrong with a field whether it was touched or not. These fields stand in the rows, so it is said once, here. */}
      <p id="lend-error">
        {lending.issue("to") ?? lending.error?.message ?? returning.error?.message ?? ""}
      </p>
      {found.match({
        pending: () => <p id="books-wait">Looking</p>,
        error: (e) => <p id="books-wrong">{e.message}</p>,
        ready: (all) => (
          <ul id="books">
            {all.map((book) => (
              <Row key={book.id} book={book} />
            ))}
          </ul>
        ),
      })}
      <h2>A new book</h2>
      <form id="add" {...adding.form}>
        <label>
          Title <input id="title" {...adding.field("title")} />
        </label>
        <span id="title-wrong">{adding.shown("title") ?? ""}</span>
        <label>
          Year <input id="year" type="number" {...adding.field("year")} />
        </label>
        {/* `text`: what stands in the field when that is no number, so that it can be said back: "18x5". */}
        <span id="year-wrong">
          {adding.shown("year") ?? ""} {adding.text("year") ?? ""}
        </span>
        <button id="add-book" type="submit" disabled={adding.pending}>
          Add
        </button>
      </form>
      <p id="add-error">{adding.error?.message ?? ""}</p>
    </main>
  );
});
