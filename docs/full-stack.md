# A whole app

From [the first hour](start.md)'s list of books to an app that people sign in to: a form, what is kept, each person's own things, and what to think of
before others may reach it. It goes on in the folder where the first hour's step 4 ended. Each step is an app that runs; every piece of code here is a
file of `scripts/outside/full/<step>`, and `scripts/outside-test.sh --full` installs each step by version in a folder of its own, checks every file,
runs it, sends it what a browser without a script sends, and opens it in a browser. `scripts/outside/guide.pl docs/full-stack.md` fails when this page
and those files differ.

It is written for somebody who knows TypeScript and React. Three things are otherwise here, and each step leans on them:

- **A component's outer function runs once.** There are no hooks and no rules for them: what is made in it, a signal or a form, lasts as long as the
  component. Only the function it returns runs again.
- **A server's function is a line with two types**, and the page calls it as if it stood there. Nothing is generated, and no route is written.
- **A page works before its script is there.** The server writes it whole; a form in it is sent by the browser itself when it has to be.

As in the first hour: a block's heading names the file in this repository, in your folder it is what follows the step's number; a file that a step
doesn't show is as it was.

## 1. A form, and how it looks

*After this step somebody can add a book with its year, is told what is wrong beside the field, and can do both with scripts turned off.*

A form is a server's function whose line says `serverForm`: what is sent is the type of its fields. The rules that a type can't say are one function,
for the page and for the server. `velvet/use` is one more line in `package.velt`.

**`scripts/outside/full/1/src/books.velt`**
```tsx
import { serverFn, serverForm } from "velvet/rpc";
import type { Rules } from "velvet/use";

export type Book = { id: number; title: string; year: number };
export type NewBook = { title: string; year: number };

export const books = {
  all: serverFn<void, Book[]>("books/all"),
  one: serverFn<number, Book>("books/one"),
  add: serverForm<NewBook, Book>("books/add"),
};

/** What the type can't say. The page asks it while one types, the server asks it again. */
export const bookRules: Rules<NewBook> = (book, issues) => {
  if (book.title.trim() === "") {
    issues.wrong("title", "A book has a title.");
  }
  if (!Number.isInteger(book.year) || book.year < 1 || book.year > 2100) {
    issues.wrong("year", "A year from 1 to 2100.");
  }
};
```

The answer is `handleForm`. `check` is the same rules: what the page said while somebody typed is comfort, the server's word counts. `next` says where
a browser goes that sent the form by itself, and `refill` which fields have their text again when something was wrong: a field that isn't named, a
password say, is nowhere in the answer.

**`scripts/outside/full/1/src/answers.velt`**
```tsx
  add: handleForm(books.add, {
    authorize: everyone,
    check: bookRules,
    handler: async ({ input }) => {
      const title = input.title.trim();
      const year = input.year;
      const id = shelf.with((s): number => {
        s.years.push(year);
        return s.titles.push(title);
      });
      return { id, title, year };
    },
    invalidates: () => ["books"],
    // Where a browser goes that sent the form by itself, and what of it is filled in again when something was wrong.
    next: () => "/",
    refill: ["title", "year"],
  }),
```

In the page the form is made once, in the component's outer function, and handed that function's whole argument first. Its `form` and `field(name)`
are spread onto the tags: a field has its value, says when it is wrong, and is bound both ways. `shown(name)` is what is wrong with a field once it
was left or sending was tried; nobody is told off while they type.

**`scripts/outside/full/1/src/pages.velt`**
```tsx
const Home = component<PageProps<typeof home>>((c) => {
  const all = c.useData("books", () => books.all());
  const adding = useForm(c, books.add, { first: { title: "", year: 2027 }, rules: bookRules });
  return () => (
    <section>
      <ul id="books">
        {(all.value ?? []).map((one) => (
          <li key={one.id}>
            <Link to={book.to({ id: `${one.id}` })}>{one.title}</Link> {one.year}
          </li>
        ))}
      </ul>
      <form id="add" {...adding.form}>
        <label>
          Title <input id="title" {...adding.field("title")} />
        </label>
        <span id="title-wrong">{adding.shown("title") ?? ""}</span>
        <label>
          Year <input id="year" type="number" {...adding.field("year")} />
        </label>
        <span id="year-wrong">{adding.shown("year") ?? ""}</span>
        <button id="send" disabled={adding.pending}>
          Add
        </button>
      </form>
      <p id="error">{adding.error?.message ?? ""}</p>
    </section>
  );
});
```

With the page's script the form is sent in place, and the list, which is asked for under the key `"books"`, is asked for again because the answer
`invalidates` it. Without one the browser sends the form itself: when it went well it is led on with a 303, and when not, the server writes the page
again with status 422, what was wrong, and what was typed. For that the server hands `answer` the function that writes a page. The form says in its
own address on which page it stands (`/rpc/books/add?from=%2F`), so a second try from the page that was written again leads back as well.

**`scripts/outside/full/1/src/server.velt`**
```tsx
/** The page at a request's address. */
async function page(request: Request): Promise<Response> {
  const out = new ServerOut(request, request.signal);
  return await app.within(out, () => pageResponse((to) => App({}, to), out, shell));
}

async function answer(request: Request): Promise<Response> {
  // (`page`: a form that a browser sent by itself and that had something wrong is answered with its page, written again.)
  const called = await app.answer(request, { page });
  if (called !== null) {
    return called;
  }
  const { pathname } = new URL(request.url);
  if (pathname === "/page.js") {
    return new Response(await readFile("page.js"), {
      headers: { "content-type": "text/javascript" },
    });
  }
  if (pathname === "/books.css") {
    return new Response(await readFile("public/books.css"), {
      headers: { "content-type": "text/css" },
    });
  }
  return await page(request);
```

The stylesheet is an ordinary file, `public/books.css`, which the shell names and the server hands out as it is: no bundler and no plugin. One thing
in it is worth copying: what is wrong with a field keeps its place when it says nothing, so that no button moves under the mouse that presses it.

**`scripts/outside/full/1/public/books.css`**
```css
/* What is wrong stands beside its field and keeps its place when it says nothing: the button must not move while it is pressed. */
#title-wrong,
#year-wrong,
#error {
  min-height: 1.5rem;
  color: #b3261e;
}
```

More: [`useForm`](../packages/rpc/src/form.velt), [`handleForm`](../packages/rpc/src/handle.velt), and what a browser's own form may be trusted with
in [E39](epics/E39-server-functions.md), "From where".

## 2. What is kept

*After this step what the app keeps is one file, which a test asks as the answers do; the answers are a few lines each.*

What is kept had its place in the file of the answers. It gets a file of its own that knows nothing of a request: plain calls. It is the one file
that changes when the books go into a database. Requests come on several threads, so what they share lies behind a lock; under the lock stand plain
lists and loops, and a book is made of them outside it. `velvet/core` is one more line in `package.velt`. The shelf begins empty now.

**`scripts/outside/full/2/src/store.velt`**
```tsx
import { defineInjectable } from "velvet/core";
import type { Book } from "./books";

class Rows {
  titles: string[] = [];
  years: number[] = [];
}

/** What the app keeps. Nothing here knows of a request: plain calls, which a test makes as the answers do. */
export class Store {
  // Requests come on several threads: what they share lies behind a lock. (Under it only plain lists and loops.)
  readonly #rows: shared<Mutex<Rows>> = shared(new Mutex<Rows>(new Rows()));

  /** The new book's number: its place on the shelf. */
  add(title: string, year: number): number {
    return this.#rows.with((rows): number => {
      rows.years.push(year);
      return rows.titles.push(title);
    });
  }
  all(): Book[] {
    const [titles, years] = this.#rows.with(
      (rows): [string[], number[]] => [[...rows.titles], [...rows.years]],
    );
    return titles.map((title, at) => ({ id: at + 1, title, year: years[at] }));
  }
  one(id: number): Book | null {
    return this.all().find((book) => book.id === id) ?? null;
  }
}

/** The program's one. */
const KEPT = new Store();

/** As a request's functions find it: the program's own, or the one that a test gives in its place. */
export const store = defineInjectable<Store>("store", (): Store => KEPT);
```

A function finds it with `inject`, which it is handed beside its `input`. What `inject` gives is the program's own store, or the one that a test has
given in its place:

**`scripts/outside/full/2/src/answers.velt`**
```tsx
  add: handleForm(books.add, {
    authorize: everyone,
    check: bookRules,
    handler: async ({ input, inject }) => {
      const title = input.title.trim();
      return { id: inject(store).add(title, input.year), title, year: input.year };
```

A test asks the store by plain calls, and the answers as anybody on the network would, without a network: `TestAsker` runs them with all that a call
goes through, who may, the types and the rules.

**`scripts/outside/full/2/tests/store.test.velt`**
```tsx
describe("the answers", () => {
  it("keep in the store that they are given, and ask the rules again", async () => {
    const kept = new Store();
    const asker = new TestAsker(bookAnswers).give(store, kept);
    const made = await asker.run(() => books.add({ title: " Emma ", year: 1815 }));
    expect(`${made.id} ${made.title}`).toBe("1 Emma");
    expect(kept.all().length).toBe(1);
    await expect(asker.run(() => books.add({ title: " ", year: 1815 }))).rejects.toThrow(
      "Something in it isn't right",
    );
    expect(kept.all().length).toBe(1);
  });
```

```sh
velt test
```

More: [`TestAsker`](../packages/rpc/src/testing.velt); how the shelf keeps people, books and sessions behind one lock:
[`apps/shelf/src/server/store.velt`](../apps/shelf/src/server/store.velt).

