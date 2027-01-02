# velvet/rpc

A function that runs on the server is called from a page, a window or a phone as if it stood beside the caller, with its types. The caller gets
the call and never the body. What is decided and why: [E39](https://github.com/velt-lang/velvet/blob/main/docs/epics/E39-server-functions.md).

**Runs on:** the server, wherever Velt does, tested on macOS (Apple chips), Windows 11 (x64) and Linux (x64). Called from a window of `velvet/native` and from another server;
from a page's script only from a checkout of Velvet's repository so far, tested in Chromium.

```sh
velt add velvet/session
velt add velvet/rpc
```

All of it in one file, with the asker of `velvet/rpc/testing` in the network's place:

```ts
import { serverFn } from "velvet/rpc";
import { handle, handlers } from "velvet/rpc/server";
import { TestAsker } from "velvet/rpc/testing";
import { everyone } from "velvet/session";

const lines = { greet: serverFn<string, string>("greet") };
const answers = handlers(lines, {
  greet: handle(lines.greet, { authorize: everyone, handler: async ({ input }) => `Hello ${input}` }),
});

async function main() {
  console.log(await new TestAsker(answers).run(() => lines.greet("Ann")));
}
```

```text
Hello Ann
```

## Three files

**The lines**, for everybody: one for each function. The text in quotes is its address and never changes.

```ts
// books.ts
import { serverFn } from "velvet/rpc";

export type Book = { id: number; title: string };
export const books = {
  all: serverFn<void, Book[]>("books/all"),
  add: serverFn<{ title: string }, Book>("books/add"),
};
```

**The answers**, which only the server's main program imports: one for each line, or it doesn't compile.

```ts
// server/books.velt
import { handle, handlers, ServerFnError } from "velvet/rpc/server";
import { books } from "../books";
import { shelf } from "./shelf";
import { users } from "./users";

export const bookHandlers = handlers(books, {
  all: handle(books.all, { authorize: users.anyone, handler: async ({ inject }) => inject(shelf).all() }),
  add: handle(books.add, {
    authorize: users.signedIn,
    check: ({ title }, issues) => {
      if (title === "") {
        issues.wrong("title", "A book has a title.");
      }
    },
    handler: async ({ input, who, inject }) => {
      if (inject(shelf).has(input.title)) {
        throw new ServerFnError(409, "We have this one already.", "taken");
      }
      return inject(shelf).add(input.title, who);
    },
    invalidates: () => ["books"],
  }),
});
```

`shelf` is the app's own store, made with `defineInjectable` of `velvet/core`: a test can give another one. On a server it is made for each request, so what all of them share is
made once and given out: `defineInjectable<Shelf>("shelf", () => KEPT)`. `users` is below, at "Who is signed in".

**The server**, which gives each request to the app first (`serve` is `velt/net/http/server`'s, and `page` writes the app's page). `from` is
the caller's address, which signing in can't do without:

```ts
const app = createServerApp({ functions: [...bookHandlers, ...userHandlers], known: "https://books.example" });
await serve({ port: 3000 }, async (request, info) =>
  await app.answer(request, { from: info.remoteAddr.hostname }) ?? await page(request));
```

A call is then `await books.add({ title: "Kindred" })`, wherever it stands.

## What happens to a call, in this order

1. **Who may.** `authorize` can't be left out: `everyone`, `users.anyone` (a stranger is `null`), `users.signedIn` (401 for a stranger), or
   `users.signedIn.only((user) => user.admin)` (403 for the others). It gives `who` its type. Nothing that was sent is read before.
2. **What was sent is of its type, or the function doesn't run.** A missing field, another type, a field too many: `InputError`, with the field's
   name. Only what can travel compiles as a line's type. At most `largest` KB are taken (100 if nothing is said), and no more than 100,000 things
   are made of one text.
3. **`check`** says what the type can't: `issues.wrong("title", "…")` for a field, `issues.whole("…")` for all of it. The caller gets an
   `InputError` with all of them.
4. **`allows`**: whether this one may do it to that thing, `({ input, who }) => who.id === input.owner`. No: 403.
5. **The handler.** It is given `input`, `who`, `request`, `response` (a status from 200 to 299, and headers), `gone` (aborted when nobody waits
   any more), `last` and `inject`, which finds the stores of this request.
6. **`invalidates`** names what is another now, by the keys of `useData`: `"books"` covers `"books"`, `["books"]` and `["books", 7]`, never
   `"bookshop"`. Each load that the caller shows and that is covered asks anew by itself, in a page and in all windows of a program, before the
   call's own promise is through. Nobody waits for the loads. Two callers ask for nothing anew: a call that runs in place while a page is written, as that
   page is written once; and a program that answers calls itself, whose own calls come from the threads of its requests.

## Errors

An error that is meant for the caller is thrown as one: `throw new ServerFnError(409, "We have this one already.", "taken")`. Its status, its
text and its code arrive. **Everything else that a function throws arrives as status 500 with a number and nothing of its text**: that stays on
the server, for `onError` of `createServerApp` or, without it, in the error output, under the same number.

The caller sees a `ServerFnError` (with `status` and `code`), an `InputError` (with `issues`), `OutOfDate` when it is of another version than the
server and the two don't understand each other any more, or `Unreachable` when no answer of the app's server came: no network, something else
answered, it took too long. After `Unreachable` the function may have run all the same, so nothing is ever sent a second time by itself.

## What a server has to be told

| `createServerApp({ … })` | |
|---|---|
| `functions` | all that may be called. What isn't in the list is there for nobody; the same name twice throws at the start. |
| `known` | the address by which the server is known outside, `"https://books.example"`. **Say it on every server that others reach.** Without it every name that leads to the server counts as the app's own, and what `everyone` may call is open to the pages of whoever points a name there. Behind something that does https for the server, calls from the app's own pages are refused until it is said; the log says so once, with the line to write. |
| `origins` | other sites whose pages may call as well. Their calls bring no cookie of ours. A window's or a phone's app needs no mention. |
| `proxies` | how many servers of one's own stand before this one. So many names from the end of `X-Forwarded-For` count, and no more: the rest is written by whoever sends. Without it the header isn't read. |
| `patience` | seconds that a function may take; then the caller gets 504 and `gone` is aborted. The function runs on until it looks at `gone`. |
| `version` | which version of the app this is. A caller of another one whose call doesn't fit gets `OutOfDate`, and not a mistake of its own. |
| `middleware` | around each function, the first outermost: for counting, or for refusing who asks too often. Count before `go()`, not after. |
| `onError` | an error that wasn't meant for the caller, with the number the caller was told. |

`app.answer(request, { from })` takes the address at the other end of the line, for a middleware that counts by it. It gives `null` for an
address that isn't a function's (`/rpc/…`), and the page is written then.

## Who calls

- **A page** needs nothing: its calls go to where it came from, with its cookies, and no other site's page can send them.
- **A page while the server writes it:** `app.within(out, () => pageResponse(…))`. A component's call runs right there, without a network, as the
  one who asked for the page, and through everything a call from outside goes through.
- **A window or a phone** says once where the server is, before the first call:
  `connectTo({ url: "https://books.example", version, cookies })` from `velvet/rpc/connect`. `cookies` keeps who is signed in between two starts,
  in a place of the system's for secrets. Its two functions may be called from any thread: what they change themselves goes behind a lock
  (`shared(new Mutex(…))`), or into a file. Only https, but for the machine itself. `patience` (30 seconds) and `largest` (8 MB of an answer) can
  be said there.

## Who is signed in

`velvet/session` has the cookie and who it stands for. `people` is a store of the app's own, as `shelf` is:

```ts
export const session = defineSession<{ user: number }>({ keys: () => [process.env.SESSION_KEY!], at: () => KNOWN });
export const users = defineAccess<User>(async ({ request, last }) => {
  const held = session.read(request);
  return held === null ? null : await last.inject(people).find(held.user);
});
```

- `at` is the address that `createServerApp` has as `known`. The cookie is `Secure` and called `__Host-session`, but where that address is http on one's own
  machine: Safari keeps no such cookie there. What a request says of itself counts for nothing.
- The cookie is signed and not hidden: it holds an id, never a secret. Each key is at least 32 bytes of chance and comes from the surroundings.
  A new key is put before the old one, which goes when its last cookie is too old.
- Signing in: `session.write(response.headers, { user: user.id })`, then `users.set(last, user)` when the same answer goes on to show something.
  Signing out: `session.end(response.headers)`.
- A page that shows who is signed in must not be kept by a cache for the next visitor. One that finds its user by `users.of(out)` is marked so by
  itself. **An app that calls `session.read` by itself says `Cache-Control: private` for that page by itself as well.**
- Whoever has a copy of a cookie is that user until its time is over. To put somebody out at once takes a list on the server, and an entry's id
  in the session.

## Passwords, and who guesses at them

Everybody on the network can call the function that signs in, a thousand times a minute. `defineSignInBrake` makes them wait:

```ts
const signIns = defineSignInBrake({ keys: () => [process.env.SESSION_KEY!], at: () => KNOWN });

export const userHandlers = handlers(accounts, {
  signIn: handle(accounts.signIn, {
    authorize: everyone,
    handler: async ({ input, request, response, from, inject }) => {
      const kept = inject(people).passwordOf(input.name);
      const right = await signIns.check(
        { name: input.name, kept, from, request, response },
        () => verifyPassword(input.password, kept ?? NOBODY),
      );
      if (!right) throw new ServerFnError(403, "The name or the password isn't right.");
      session.write(response.headers, { user: inject(people).idOf(input.name) });
    },
  }),
});
```

`verifyPassword` and `NOBODY` are the app's own: [A whole app, part 3](https://github.com/velt-lang/velvet/blob/main/docs/full-stack.md#3-signing-in) has them, and the whole of signing in.

- Three misses are free, from one place and for one name from there. Then each doubles a wait, from two seconds to five minutes, and `check` throws 429
  with a sentence for the page. A name that is tried from everywhere waits after a hundred. Who doesn't try for an hour is
  forgotten. A try that is refused lengthens no wait, but it is one for that hour: whoever goes on knocking stays held.
- A browser that signed in as that name before is known by a cookie of its own, which opens nothing. It is counted by itself, so strangers who miss in
  somebody's name don't keep that one out.
- A few passwords are compared at one time. Who comes then is told to come again, 503, and that was no try.
- `kept` is what is stored for `name`, looked up by that very name; null when nobody has it, and then the answer is no, whatever the comparison says.
  `kept ?? NOBODY`: it takes as long as a wrong password all the same, as the same work is done against a text that fits none.
- **`from` has to be the caller's address.** Give it to `app.answer(request, { from })`, and say by `proxies` how many servers of your own stand before
  this one. Without an address `check` throws; with the address of your own proxy for everybody, everybody is one caller.
- **What it doesn't do.** The counts are in the memory of one process: each of several servers has its own, and a restart forgets them. Many addresses
  that try many names, each a few times, aren't held; what stands before the server has to help there. No account is ever locked for good.

## In a test

`velvet/rpc/testing` runs the functions without a network and without a cookie, through `authorize`, `check` and `allows` as for a real call:

```ts
const asker = new TestAsker(bookHandlers).as(users, ann).give(shelf, emptyShelf);
expect((await asker.run(() => books.add({ title: "Kindred" }))).title).toBe("Kindred");
```

What is sent and what comes back go through their written form, so a field that wouldn't arrive doesn't arrive in the test either. The
functions are for everybody on the network, whatever a page shows: a test of one that matters also sends what no page would, as a stranger and
as the wrong user.
