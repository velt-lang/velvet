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

As in the first hour: a block's heading names the file in this repository, in your folder it is what follows the step's number. The steps are longer
now, so the text shows what is new in a file and not all of it. Each step begins with **In your folder**: the files that it makes or changes, each a
link to the whole of it. Take them from there, and read here why they are as they are. After a change of `package.velt` run `velt install`. Each step
runs with `velt run src/server.velt`, at `http://127.0.0.1:3000`.

## 1. A form, and how it looks

*After this step somebody can add a book with its year, is told what is wrong beside the field, and can do both with scripts turned off.*

**In your folder:** [`package.velt`](../scripts/outside/full/1/package.velt), [`src/answers.velt`](../scripts/outside/full/1/src/answers.velt), [`src/pages.velt`](../scripts/outside/full/1/src/pages.velt), [`src/server.velt`](../scripts/outside/full/1/src/server.velt), a new
[`public/books.css`](../scripts/outside/full/1/public/books.css), and `src/books.velt`, which is here whole. `package.velt` has one more package, `velvet/use`.

A form is a server's function whose line says `serverForm`: what is sent is the type of its fields. The rules that a type can't say are one function,
for the page and for the server.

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
password say, is nowhere in the answer. `handleForm` comes from `velvet/rpc/server`, and the year has to be kept as well: `years` beside `titles` in
`Shelf`, and given by `all`.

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

In the page `useForm` comes from `velvet/rpc` (`velvet/use` has one of that name too, for a form that no server answers). The form is made once, in
the component's outer function, and handed that function's whole argument first. Its `form` and `field(name)` are spread onto the tags: a field has
its value, says when it is wrong, and is bound both ways. `shown(name)` is what is wrong with a field once it was left or sending was tried;
nobody is told off while they type.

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

**In your folder:** [`package.velt`](../scripts/outside/full/2/package.velt) (one more package, `velvet/core`), [`src/answers.velt`](../scripts/outside/full/2/src/answers.velt), a new test
[`tests/store.test.velt`](../scripts/outside/full/2/tests/store.test.velt), and a new `src/store.velt`, which is here whole.

What is kept had its place in the file of the answers. It gets a file of its own that knows nothing of a request: plain calls. It is the one file
that changes when the books go into a database. Requests come on several threads, so what they share lies behind a lock; under the lock stand plain
lists and loops, and a book is made of them outside it. The shelf begins empty now.

What is made once and only read after that, files from the disk or a list that never changes, needs no lock: it is a constant of the module in
`shared(…)`, `const FILES = shared(new Files("public"))`, and every request reads that one. A function that holds such a thing by itself gives each request
a copy of all of it.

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


## 3. Signing in

*After this step somebody signs in with a name and a password, only who is signed in adds a book, and signing out ends it at once, in every browser.*

**In your folder:** [`src/answers.velt`](../scripts/outside/full/3/src/answers.velt), [`src/pages.velt`](../scripts/outside/full/3/src/pages.velt), [`src/server.velt`](../scripts/outside/full/3/src/server.velt), [`src/store.velt`](../scripts/outside/full/3/src/store.velt), [`tests/store.test.velt`](../scripts/outside/full/3/tests/store.test.velt),
a new [`src/passwords.velt`](../scripts/outside/full/3/src/passwords.velt), and the new `src/people.velt` and `src/users.velt`, which are here whole.

Two lines more, forms both, and one function that says who asks. They get a file of their own, for the page and for the server:

**`scripts/outside/full/3/src/people.velt`**
```tsx
import { serverFn, serverForm } from "velvet/rpc";

export type SignIn = { name: string; password: string };

export const people = {
  /** The name of whoever asks; "" for a stranger. */
  me: serverFn<void, string>("people/me"),
  /** Its error is one sentence, whether the name is unknown or the password wrong. */
  signIn: serverForm<SignIn, void>("people/sign-in"),
  signOut: serverForm<void, void>("people/sign-out"),
};
```

A cookie says who somebody is. `defineSession` signs it, so nobody can write one; it is not hidden, so it holds an id and never a secret. Its key comes
from the surroundings. The id names a session that the store keeps, and `defineAccess` says how a request's person is found from it. `velvet/session` is
in `package.velt` since the first hour. `at` is the address by which the server is known, which `server.velt` has told `createServerApp` so far: it moves to a file of
its own, [`known.velt`](../scripts/outside/full/3/src/known.velt). The cookie goes over https alone, unless that address is http on your own machine.

**`scripts/outside/full/3/src/users.velt`**
```tsx
import { randomBytes } from "velt/crypto";
import { hexEncode } from "velt/encoding";
import { defineAccess, defineSession } from "velvet/session";
import { KNOWN } from "./known";
import { store } from "./store";
import type { Person } from "./store";

// What the cookies are signed with: from the surroundings, never from the source. Without it a key for this run alone: whoever is signed in is
// signed out when the server starts again.
const KEY: string = process.env.BOOKS_KEY ?? hexEncode(randomBytes(32));

/** The cookie holds the id of a session that the store keeps, and no more: so signing out ends it at once, also for whoever kept a copy of it. */
export const session = defineSession<{ id: string }>({ keys: () => [KEY], at: () => KNOWN });

/** Who a request comes from; null: a stranger. It is looked for once in a request, however many ask. */
export const users = defineAccess<Person>(async ({ request, last }) => {
  const kept = session.read(request);
  return kept === null ? null : last.inject(store).who(kept.id);
});
```

[The store](../scripts/outside/full/3/src/store.velt) keeps, for each name, what `hashPassword` made of the password, and the sessions (`begin`,
`who`, `end`, as plain as its books); a session
that is taken out of it is over, whoever still has its cookie.

A password is never kept, and never compared by `===`. Until Velt's own `hashPassword` and `verifyPassword` are in your version, copy
[`passwords.velt`](../scripts/outside/full/3/src/passwords.velt) into `src`: the same two names, a salt for each password, and a comparison that
doesn't tell by its time how much was right.

Signing in is a form like the one for a book. Three things in it are there on purpose. Its error is one sentence, whether nobody has the name or the
password is wrong, and an unknown name costs the same work as a wrong password: a stranger learns nothing of who is here. Every signing in begins a new
session and ends the one that the browser came with. And `refill` names the name alone.

**`scripts/outside/full/3/src/answers.velt`**
```tsx
/** One sentence, whether nobody has the name or the password is wrong: a stranger learns nothing of who is here. */
const NOT_RIGHT = "The name or the password isn't right.";
/** Kept as a password is, and no password fits it: an unknown name takes as long as a wrong password, because the same work is done against this. */
const NOBODY =
  "pbkdf2-sha256$600000$AAAAAAAAAAAAAAAAAAAAAA==$AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA=";
/** The longest name and password that are looked at: each round of a password's key hashes all of it. */
const LONGEST = 200;
```

`NOBODY` has to be a whole kept text with as many rounds as `hashPassword` makes. With `""` in its place everything works and every test passes, but
an unknown name is answered at once and a wrong password after a second: whoever has a clock learns who is here.

**`scripts/outside/full/3/src/answers.velt`**
```tsx
  signIn: handleForm(people.signIn, {
    authorize: everyone,
    check: (input, issues) => {
      if (input.name === "" || input.name.length > LONGEST) {
        issues.wrong("name", "A name, please.");
      }
      if (input.password === "" || input.password.length > LONGEST) {
        issues.wrong("password", "A password, please.");
      }
    },
    handler: async ({ input, request, response, inject }) => {
      const kept = inject(store);
      const password = kept.passwordOf(input.name);
      const right = await verifyPassword(input.password, password ?? NOBODY);
      if (!right || password === null) {
        throw new ServerFnError(403, NOT_RIGHT);
      }
      // A new session at each signing in, and the one that the browser came with ends: what somebody else may have put there is nobody's.
      const old = session.read(request);
      if (old !== null) {
        kept.end(old.id);
      }
      session.write(response.headers, { id: kept.begin(input.name) });
    },
    invalidates: () => ["me"],
    next: () => "/",
    // (Not the password: it is nowhere in the answer.)
    refill: ["name"],
  }),
```

`authorize` is where a function says who may call it, and it is the only place that counts: everybody on the network can send the form for a new book,
whatever a page shows. `users.signedIn` answers a stranger with 401, and hands the function its `who`; `users.anyone` lets everybody in and says `null`
for a stranger.

**`scripts/outside/full/3/src/answers.velt`**
```tsx
  add: handleForm(books.add, {
    // Whatever the page shows, everybody on the network can send this form: who may is said here.
    authorize: users.signedIn,
```

**`scripts/outside/full/3/src/answers.velt`**
```tsx
  me: handle(people.me, {
    authorize: users.anyone,
    handler: async ({ who }) => who?.name ?? "",
  }),
```

The page asks who is signed in as it asks for the books. A page that was written for somebody says of itself that no cache between may keep it for
the next one; that comes with asking. Signing out is a form without fields: its line says where it is sent. Its answer, `signOut` in the
same file, ends the session in the store and takes the cookie back.

**`scripts/outside/full/3/src/pages.velt`**
```tsx
  const me = c.useData("me", () => people.me());
```

**`scripts/outside/full/3/src/pages.velt`**
```tsx
          <form id="sign-out" action={people.signOut.action} method="post">
            <span id="who">{me.value}</span> <button>Sign out</button>
          </form>
```

The page for signing in is one more `route` and one more `page`, with a form written as the one for a book
([`pages.velt`](../scripts/outside/full/3/src/pages.velt)). When it went well the browser is led to
`next` as a whole new page, with the script and without: nothing that the page held of a stranger is kept for who is signed in now. Keep it so for signing in and
out. Another form that leads somewhere, a booking say, may go on within the page: `useForm`'s `onNext` is handed the path, for the router.

The server's program is given both lists of answers, `[...bookAnswers, ...peopleAnswers]`, and says who is there at the start; for that `store.velt`
exports `KEPT` now:

**`scripts/outside/full/3/src/server.velt`**
```tsx
  for (const pair of (process.env.BOOKS_PEOPLE ?? "").split(" ")) {
    const at = pair.indexOf(":");
    if (at > 0) {
      KEPT.addPerson(pair.slice(0, at), await hashPassword(pair.slice(at + 1)));
```

```sh
BOOKS_KEY=$(openssl rand -hex 32) BOOKS_PEOPLE="ann:correct-horse-battery" velt run src/server.velt
```

Signing in takes a second or some: that is the work that makes a stolen list of passwords hard to use, and `velt run` doesn't optimise it. It was
tried in Chromium, and with the shelf, which does it in the same way, in Firefox and Safari's engine too ([browsers](framework/browsers.md)). Here there is no HTTPS, and the cookie isn't `Secure`. Where others reach your
server, `KNOWN` is the address with https that they see, and then it is.

In a test somebody is signed in without a cookie: `new TestAsker(bookAnswers).as(users, { name: "ann" })`.

`BOOKS_PEOPLE` is for trying alone: its people are parted by blanks, so no password has one, and a password on a command line stays in the shell's
history. What this step leaves open, on purpose, until step 6: nothing slows somebody down who tries a thousand passwords.

More: [`defineSession`](../packages/session/src/session.velt), [`defineAccess`](../packages/session/src/access.velt); what the shelf does beyond
this, a session that gets too old: [`apps/shelf/README.md`](../apps/shelf/README.md).

## 4. Each person's own things

*After this step a book says whose it is, and only who added it can take it away, whatever anybody sends by hand.*

**In your folder:** [`src/books.velt`](../scripts/outside/full/4/src/books.velt), [`src/answers.velt`](../scripts/outside/full/4/src/answers.velt), [`src/pages.velt`](../scripts/outside/full/4/src/pages.velt), [`src/store.velt`](../scripts/outside/full/4/src/store.velt), [`tests/store.test.velt`](../scripts/outside/full/4/tests/store.test.velt).

A book gets an owner, `owner: string` in its type, and a number of its own: its place on the shelf won't do any more, or the next book would have the
number of one that was taken away ([the store](../scripts/outside/full/4/src/store.velt) counts them). There is one more line, a form for taking a
book away:

**`scripts/outside/full/4/src/books.velt`**
```tsx
  remove: serverForm<{ book: number }, void>("books/remove"),
```

Whose a book is comes from `who`, the person that `authorize` found, and never from a field: a form says what somebody wants, not who they are.

**`scripts/outside/full/4/src/answers.velt`**
```tsx
    // `who`: the one that `authorize` found. The book is theirs, whatever was sent: no field of a form says whose something is.
    handler: async ({ input, who, inject }) => {
      const title = input.title.trim();
      const id = inject(store).add(title, input.year, who.name);
      return { id, title, year: input.year, owner: who.name };
    },
```

`authorize` says who may call a function at all. `allows` says it for what was sent: this book, by this person. It runs before the function, with the
input already read into its type, and a no is a 403. A book that isn't there is refused with the same answer as somebody else's, so nobody learns
which numbers there are.

**`scripts/outside/full/4/src/answers.velt`**
```tsx
  remove: handleForm(books.remove, {
    authorize: users.signedIn,
    // Who is signed in may call it; `allows` says for WHICH book: only their own. A book that isn't there is nobody's, and the answer is the
    // same 403: nobody learns which numbers there are.
    allows: ({ input, who, inject }) => inject(store).one(input.book)?.owner === who.name,
    handler: async ({ input, inject }) => {
      inject(store).remove(input.book);
    },
    invalidates: () => ["books"],
    next: () => "/",
  }),
```

The page shows the button to the owner alone. That is comfort and no more: the page is not where it is decided. As many forms as books can't all
be the one `useForm` of the page, so these are written out: the line says where it is sent, and which book is meant is a hidden field.

**`scripts/outside/full/4/src/pages.velt`**
```tsx
            {/* Shown to its owner alone, for comfort: whether somebody may is said on the server. Which book is meant is a hidden field. */}
            {one.owner === me.value && (
              <form action={books.remove.action} method="post">
                <input type="hidden" name="book" value={`${one.id}`} /> <button>Take away</button>
              </form>
            )}
```

The test is the one that matters most in an app where people have things: somebody else, signed in, asks for what isn't theirs.

**`scripts/outside/full/4/tests/store.test.velt`**
```tsx
  it("lets only who added a book take it away, and gives its number to no other", async () => {
    const kept = new Store();
    const ann = new TestAsker(bookAnswers).give(store, kept).as(users, { name: "ann" });
    const ben = new TestAsker(bookAnswers).give(store, kept).as(users, { name: "ben" });
    const hers = await ann.run(() => books.add({ title: "Kindred", year: 1979 }));
    expect(hers.owner).toBe("ann");
    // (One that isn't there is refused with the same words.)
    for (const book of [hers.id, 7]) {
      await expect(ben.run(() => books.remove({ book }))).rejects.toThrow();
    }
    expect(kept.all().length).toBe(1);
    await ann.run(() => books.remove({ book: hers.id }));
    expect(kept.all().length).toBe(0);
    expect((await ben.run(() => books.add({ title: "Dune", year: 1965 }))).id).toBe(2);
  });
```

More: `allows` in [`handleForm`](../packages/rpc/src/handle.velt); lending, and what only an owner may, in
[`apps/shelf/src/server/answers.velt`](../apps/shelf/src/server/answers.velt).

## 5. A search that follows

*After this step the list follows each letter that somebody types, its address says what was looked for, and it works without a script as well.*

**In your folder:** [`src/books.velt`](../scripts/outside/full/5/src/books.velt), [`src/store.velt`](../scripts/outside/full/5/src/store.velt), [`src/answers.velt`](../scripts/outside/full/5/src/answers.velt), [`src/pages.velt`](../scripts/outside/full/5/src/pages.velt), [`tests/store.test.velt`](../scripts/outside/full/5/tests/store.test.velt).

What somebody looks for belongs in the address: then a link to it shows the same, a new load keeps it, and the server writes the page with the right
books in it. A route says which names its address may have after the `?`, each with a type. `text()` is `""` when it isn't there.

**`scripts/outside/full/5/src/pages.velt`**
```tsx
export const home = route("/", { query: { q: text() } });
```

The function takes the words now, and looks for each of them in the titles ([the store](../scripts/outside/full/5/src/store.velt)). Anybody can send it
any text, so its length has a bound on the server:

**`scripts/outside/full/5/src/answers.velt`**
```tsx
    handler: async ({ input, inject }) => {
      if (input.length > 100) {
        throw new ServerFnError(400, "A hundred letters at most.");
      }
      return inject(store).found(input);
    },
```

In the page the words are a part of the key, and the key is a function: when it gives another one, the page asks again. Nothing else has to be said, and
no answer comes too late: one for older words is thrown away. The `signal` ends its question as well: the browser gives the request up, and the
connection is free for the next. What the server has begun for it may run to its end all the same.

Without `keepPrevious` a new key begins with nothing, which is right for another book's page and wrong here: the list would be empty for a moment at
each letter. With it what was found stays, and `all.state` is `"refreshing"`, until the new answer is there.

**`scripts/outside/full/5/src/pages.velt`**
```tsx
  // Other words are another question. What was found stays until its answer is there, so the list doesn't blink at each letter.
  const all = c.useData(
    () => ["books", props.query.q],
    ({ signal }) => books.all(props.query.q, { signal }),
    { keepPrevious: true },
  );
```

When the question for the new words fails, what was found for the old ones is gone with it: it would pass for an answer. So there is an error and no
value, and the page says the error in place of a count:

**`scripts/outside/full/5/src/pages.velt`**
```tsx
  // An error is said in place of a count. (`value` may stand beside it: what these very words had found before they were asked for again.)
  const found = () => (all.error === null ? all.value ?? [] : []);
  const says = () =>
    all.error?.message ?? (all.value === undefined ? "Looking" : `${found().length} found`);
```

The form is an ordinary one. Without a script the browser sends it by itself, with `GET`, which puts the field's name and text into the address:
the page that comes back is the one of `/?q=…`. The button is for who has no script.

**`scripts/outside/full/5/src/pages.velt`**
```tsx
      <form id="find" role="search" action="/" method="get" onSubmit={(e) => e.preventDefault()}>
        <label>
          Look for <input id="q" type="search" name="q" model={words} />
        </label>
        <noscript>
          <button>Find</button>
        </noscript>
      </form>
      <p id="count" role="status">
        {says()}
      </p>
      <ul id="books">
        {found().map((one) => (
```

With the script each letter goes into the address at once. The field has a signal of its own for that, and two watches: the address follows the field,
by `replace` and not by `push`, or "back" would take one letter away; and the field follows the address, so that the link to all books empties it.

**`scripts/outside/full/5/src/pages.velt`**
```tsx
  // What stands in the field. The address follows it, and it follows the address: "All books" empties the field.
  const words = c.signal(props.query.q);
  c.watch(() => words.value, (now) => r.replace(home.to({ q: now })));
  c.watch(
    () => props.query.q,
    (now) => {
      words.value = now;
    },
  );
```

A new list changes only what differs: a book that was there and still is keeps its element, as each has its `key`. What a form `invalidates`,
`"books"`, is the beginning of every key of this list, so a book that is added is asked for with the words that stand there.

The test asks the function as a stranger does, and with more than it takes:

**`scripts/outside/full/5/tests/store.test.velt`**
```tsx
  it("finds each word anywhere in a title, and for none all books", async () => {
    const kept = new Store();
    kept.add("Pride and Prejudice", 1813, "ann");
    kept.add("Persuasion", 1817, "ben");
    const stranger = new TestAsker(bookAnswers).give(store, kept);
    const titles = async (words: string): Promise<string> => {
      const found = await stranger.run(() => books.all(words));
      return found.map((book) => book.title).join();
    };
    expect(await titles("")).toBe("Pride and Prejudice,Persuasion");
    expect(await titles("PER")).toBe("Persuasion");
    expect(await titles("prej pride")).toBe("Pride and Prejudice");
    expect(await titles("pride per")).toBe("");
    await expect(titles("a".repeat(101))).rejects.toThrow("A hundred letters at most.");
  });
```

Nobody waits here for somebody to stop typing. Each letter is a question, and the one before it is given up. Where a question is dear, a search over a
large database say, wait a moment before the address changes.

More: what a load does with another key, an error and an answer that comes late, in [`packages/core/src/data.velt`](../packages/core/src/data.velt).

## 6. On a server

*After this step the app runs on a machine of yours, under its own name, over https, and starts again by itself.*

**In your folder:** [`src/known.velt`](../scripts/outside/full/6/src/known.velt), [`src/users.velt`](../scripts/outside/full/6/src/users.velt), [`src/answers.velt`](../scripts/outside/full/6/src/answers.velt), [`src/server.velt`](../scripts/outside/full/6/src/server.velt), [`deploy/Caddyfile`](../scripts/outside/full/6/deploy/Caddyfile), [`deploy/books.env`](../scripts/outside/full/6/deploy/books.env), [`deploy/books.service`](../scripts/outside/full/6/deploy/books.service).

**For yourself and people who try it with you, not yet for strangers.** What is kept is in memory: **every restart empties it**, the books, who is signed
in and whom the brake below holds. A key that stays the same changes nothing in that. Before people rely on it, `src/store.velt` has to keep things in a
database; it is the only file that changes for it. What else is missing is in [the second part](full-stack-more.md).

It is one program and a few files. What is otherwise on a server than on your machine comes from its surroundings, so the same program runs in both
places, and nothing secret is in the source. These are all of them, each with what it is for:

**`scripts/outside/full/6/deploy/books.env`**
```
# The address that people type, with https and nothing after it.
BOOKS_KNOWN=https://books.example.org
# How many servers of your own stand before the program.
BOOKS_PROXIES=1
# What the cookies are signed with: openssl rand -hex 32
BOOKS_KEY=
# For trying it alone, name:password, as the passwords stand here to be read. Nobody, until you say who.
BOOKS_PEOPLE=
```

**`scripts/outside/full/6/src/known.velt`**
```tsx
/** The address by which the books are known: where people see it, the one with https. What nobody says here is your own machine. */
export const KNOWN = process.env.BOOKS_KNOWN ?? "http://127.0.0.1:3000";
```

Your own machine needs none of them. But what is right there, an address with http and a key for each run, is wrong here, and nobody would notice at
once. So a server for others says that it is one, by `BOOKS_ONLINE=1` in its service, and then the program doesn't start with half of it:

**`scripts/outside/full/6/src/server.velt`**
```tsx
/**
 * What a server for others has to be told and isn't; "": nothing is missing. Asked where the service says that it is one, BOOKS_ONLINE=1, and wherever the address is
 * one with https: what is right on your own machine must not pass for it there.
 */
function missing(): string {
  if (process.env.BOOKS_ONLINE !== "1" && !KNOWN.startsWith("https:")) {
    return "";
  }
  if (!KNOWN.startsWith("https://") || !URL.canParse(KNOWN) || new URL(KNOWN).origin !== KNOWN) {
    return `BOOKS_KNOWN is "${KNOWN}": say the address that people type, https://books.example.org, and nothing after it`;
  }
  if ((process.env.BOOKS_KEY ?? "").length < 32) {
    return "BOOKS_KEY isn't said, or is shorter than 32 signs: make one by `openssl rand -hex 32`";
  }
  return (process.env.BOOKS_PROXIES ?? "") === ""
    ? "BOOKS_PROXIES isn't said: how many servers of your own stand before this one, 1 with the one that has the certificate"
    : "";
}
```

**`scripts/outside/full/6/src/server.velt`**
```tsx
async function main() {
  if (missing() !== "") {
    console.error(`books: ${missing()}`);
    process.exit(1);
  }
```

**Another server stands before it.** It has the certificate, answers at the ports 80 and 443, and hands each request on. Every request then comes from
that one, so it writes into `X-Forwarded-For` who asked, and `proxies` says how many such notes are our own. They are
counted from the end, and nobody asks who wrote them: with one too many anybody writes there what they like, and so does whoever reaches the program past
that server. So its port stays closed to others, and when one more server comes before these, a network that hands out pages for you say, look at what each
of them hands on before you change the number. The program is told whom it talks to, `from`, and listens where only its own machine reaches it:

**`scripts/outside/full/6/src/server.velt`**
```tsx
const app = createServerApp({
  functions: [...bookAnswers, ...peopleAnswers],
  known: KNOWN,
  // How many servers of our own stand before this one. Each says from whom it has a request; what the first of them was told itself is anybody's word.
  proxies: Number(process.env.BOOKS_PROXIES ?? "0"),
});
```

**`scripts/outside/full/6/src/server.velt`**
```tsx
/** `from`: the address that the request came from, which is the server's before this one when there is one. */
async function answer(request: Request, from: string): Promise<Response> {
  // (`page`: a form that a browser sent by itself and that had something wrong is answered with its page, written again.)
  const called = await app.answer(request, { page, from });
```

**`scripts/outside/full/6/src/server.velt`**
```tsx
  // (Without a `host` only this machine reaches it: what comes from outside comes through the server that has the certificate.)
  const server = await serve(
    { port: 3000 },
    (request, info) => answer(request, info.remoteAddr.hostname),
  );
```

[Caddy](https://caddyserver.com/docs/quick-starts/reverse-proxy) is such a server, and three lines are all that it is told. It gets the certificate by itself
when the name leads to this machine, and it takes no `X-Forwarded-For` from outside. Put your own name there:

**`scripts/outside/full/6/deploy/Caddyfile`**
```
books.example.org {
	reverse_proxy 127.0.0.1:3000
}
```

**Whoever finds it will guess at passwords**, a thousand in a minute if nothing slows them. `defineSignInBrake` does, as one call around the
comparison. Three misses are free, then each doubles a wait, by where somebody calls from and by the name they try, so `from` has to be the one who
asks and not the server before this one. A browser in which ann signed in before isn't held by what strangers miss in her name:

**`scripts/outside/full/6/src/users.velt`**
```tsx
/** The brake on guessing passwords: three misses are free, then each doubles a wait, by where somebody calls from and by the name that they try. */
export const signIns = defineSignInBrake({ keys: () => [KEY], at: () => KNOWN });
```

**`scripts/outside/full/6/src/answers.velt`**
```tsx
      const right = await signIns.check(
        { name: input.name, kept: password, from, request, response },
        () => verifyPassword(input.password, password ?? NOBODY),
      );
      if (!right) {
        throw new ServerFnError(403, NOT_RIGHT);
      }
```

**The program** is built for release, on a machine with the same system as the server's: the same kind of processor, and a Linux that isn't newer.

```sh
velt build --release src/server.velt      # makes target/velt/server
```

Onto the server, into `/opt/books`, go `target/velt/server`, called `books` there, and what it reads: the folder `public`, and `page.js` where you have
made one. Without that file the page doesn't ask for it, and works as it does without a script:

**`scripts/outside/full/6/src/server.velt`**
```tsx
// The page's script, where one was made: every page works without it, and then none is asked for.
const SCRIPT = existsSync("page.js");

const shell: Shell = {
  html: `<!doctype html><title></title><link rel="stylesheet" href="/books.css"><body><div id="app"><!--app--></div>${SCRIPT ? '<script src="/page.js" defer></script>' : ""}</body>`,
};
```

Not the source, not `velt_modules`, and not Velt; and no settings, as they lie outside of what is handed out.

**It starts again by itself** when it ended by a fault or the machine was started anew. On a Linux with systemd that is a file,
`/etc/systemd/system/books.service`:

**`scripts/outside/full/6/deploy/books.service`**
```
[Unit]
Description=Books
After=network.target

[Service]
# Everything that the program reads is in this folder: public/, and page.js.
WorkingDirectory=/opt/books
ExecStart=/opt/books/books
# It is for others: without an address, a key and the servers before it, it doesn't start.
Environment=BOOKS_ONLINE=1
# The settings: a file that root alone can read, and none of the program's folder.
EnvironmentFile=/etc/books.env
# A user of its own, who reads the folder above, runs the program and can replace neither.
DynamicUser=yes
ProtectHome=yes
NoNewPrivileges=yes
Restart=on-failure

[Install]
WantedBy=multi-user.target
```

The first time, and only then, as it would put the empty settings in the place of yours:

```sh
sudo install -m 600 deploy/books.env /etc/books.env
sudo nano /etc/books.env                # your address, and a key
sudo systemctl enable --now books
journalctl -u books                     # what it said
```

For a key that others depend on systemd has a better place than a file of settings, [`LoadCredential=`](https://man7.org/linux/man-pages/man5/systemd.exec.5.html):
the program alone can read it, from a file, and it is in nobody's list of surroundings.

A newer version: build it, put the program and its files in the place of the old ones, `sudo systemctl restart books`. What was under way at that
moment is cut off, and what was kept is gone.

The trial of this step builds these very files, puts the folder together as said, with a script and without one, and starts the program behind a server
with a certificate: with each setting missing or wrong, then right, and signs in from outside. Then somebody
guesses from one place, and writes other addresses into what they send: they have to wait, and somebody elsewhere doesn't.

## What you can do now

Write an app in which people sign in and each has things of their own: forms that work with the script and without, rules written once, a store
that a test asks, functions that say who may call them and for what, and a list that follows what somebody types. And it runs on a server of yours. What it needs before a stranger gets its address, what the page's script
may hold, and the same app written to the end: [the second part](full-stack-more.md).

