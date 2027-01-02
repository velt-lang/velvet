# E39: functions of a server

`velvet/rpc`: a function that runs on a server and is called from a page, a window or a phone as if it stood beside the caller; and `velvet/session`: who is signed in.
The types are files, [packages/rpc](../../packages/rpc/src) and [packages/session](../../packages/session/src), with bodies that say `stub`;
[common/types/rpc](../../common/types/rpc) holds what must compile, what must not, and the same for `tsc`.

## What one writes

```tsx
// books.ts: for everybody, the server, a page and a window. Types and lines, no code.
export const books = {
  all: serverFn<void, Book[]>("books/all"),
  add: serverForm<NewBook, Book>("books/add"),
};

// server/books.velt: the answers. Only the server's main program leads to this file.
export const bookHandlers = handlers(books, {
  all: handle(books.all, { authorize: everyone, handler: async ({ inject }) => await inject(shelf).all() }),
  add: handleForm(books.add, {
    authorize: users.signedIn,
    check: (book, issues) => { if (book.title === "") { issues.wrong("title", "A book has a title."); } },
    handler: async ({ input, who, inject }) => await inject(shelf).add(input, who.id),
    invalidates: () => [["books"]],
  }),
});
const app = createServerApp({ functions: [...bookHandlers, ...userHandlers] });

// Any component, for every target.
import { books } from "./books";
const all = useData(() => ["books"], () => books.all());
const adding = useForm(c, books.add);   // c: the setup's context, whole
<form {...adding.form}><input {...adding.field("title")} />{adding.issue("title")}<button>Add</button></form>
```

## Decided

1. **The line is written once, and the server answers it.** Everybody has the same line, so nothing can be out of step and nothing is generated; `handle` takes the types from it, and another answer doesn't compile. `handlers` has a place for
   each line of a file: one without an answer doesn't compile either, and an answer to another line is refused, by the compiler or, when both have the same types, as the server starts. No file of a page
   names one of the server's, so nothing of a server can come into a page, whatever is built how. The price: from a call an editor leads to the line and not to the code behind it; a comment on the line says what it does.
   (Tried and left: two halves of one file, of which each program gets one. A package that several programs share gets the wrong one without a word.)
2. **The line has the name,** `"books/add"`, which is the address, `/rpc/books/add`. Files and functions may be moved and renamed; an app that is installed somewhere goes on finding it.
3. **Who may call it has to be said,** or it doesn't compile: `authorize: everyone`, `users.signedIn`, `users.signedIn.only((u) => u.admin)`. What it says is also the type of `who`: a user, a user
   or null, or nothing. So no handler reads somebody who isn't there.
4. **What comes in is of its type, or the function doesn't run.** Read by code that the compiler makes from the type, on the server: a missing field, another type, a field too many, more than 100 KB (`largest`): `InputError`
   with what is wrong where. `check` says what a type can't. No second description of the data in a library's words.
5. **Only what can travel compiles:** texts, numbers, `Date`, `bigint`, bytes, lists, `Map`, `Set` and objects of them, as long as one can tell them apart. What goes back has the fields of its type and no others: what a
   row of a database has besides stays where it is.
6. **An error's text stays on the server,** unless it was thrown for the caller: `ServerFnError(status, text, code)`. All else is a 500 with a number that is in the server's log.
7. **A plain call knows whose it is.** While a server writes a page, `books.all()` runs right there, as the one who asked for the page, without a network, and through all the same checks; and what it
   gets is its own, with the fields of the type, as if it had come over the network: a component that changes a list doesn't change the server's. A function that isn't in the server's list, or a call where nobody
   said which server, is an error that names it: never a request to oneself. In a page it goes to where the page came from, in a window or on a phone
   to the server that `connectTo` named. `app.within(out, …)` is all that a server says for it.
8. **Data that is another now** is named by the function that changes it: `invalidates`. Whoever called asks for those keys again that it shows. A text alone is the list of it: `"books"` is `["books"]`.
9. **A form works before the script is there.** `serverForm` and `handleForm` are words of their own, as only these take what a browser sends by itself.

## Who is signed in: not a part of rpc

A page that a server writes needs it without any call, and a server without functions as well. So `velvet/session` stands beside both and needs the core alone:

- `defineSession<{ user: string }>({ keys })`: a cookie, `HttpOnly; Secure; SameSite=Lax`, signed (HMAC-SHA-256), with the time it ends in what is signed. Several keys: the first signs, all are taken, so a key
  can be changed while people stay signed in. What is signed has the session's name in it, or a value of one could be handed in as another's; and the browser knows it as
  `__Host-…`, which no neighbour below the same domain can write. Only where the server's own address (`at`) is http on one's own machine it is neither `Secure` nor called so, as Safari keeps no such cookie there. It is signed and not hidden, and can't be taken back before its time: it holds an id.
- `defineAccess<User>(find)`: from a request to a user, once for each request. `users.of(out)` with a page's own `out` on a server (a window's has no request, and doesn't compile), `users.signedIn` for a function: the same answer in both. After signing in or out, when the same answer goes on to show a page (a form without a script), `users.set(last, user)` says who it is from then on: the cookie in the request is the old one.

## What happens to a call

| | |
|---|---|
| 1. address, method | `POST /rpc/<name>` of a listed function, else 404. Never `GET`: a link must not do anything |
| 2. from where | see below; 403 |
| 3. length | more than `largest`: 413, before it is read |
| 4. `middleware` | around each function: refuses by the caller's address before anything else, and learns how the call ended |
| 5. `authorize` | 401, 403. Until here nobody has looked at what was sent |
| 6. the type, `check` | 400 `InputError`; from another version of the app 409 `OutOfDate` |
| 7. `allows` | 403: this one may not do it to that thing |
| 8. `handler` | its answer, or an error; 504 after `patience`. `gone` is aborted then, and when the caller gave up; what was written stays, and no caller sends it again by itself |
| a form's `next` | a path of this app, or the function's error: `//host`, `/\host`, another scheme, a line break lead out |

**From where.** A browser takes the cookie along to whoever it sends to, so another site could press our buttons. `Sec-Fetch-Site` has to be `same-origin` and `Origin` ours (`known`, when something stands before the
server), each if it is there; one that isn't is enough for 403, and `Origin: null` is another site. A call with neither is taken only with a header of our own, which no other site's page can send without
asking first, and that is never allowed; its cookies count, as an app sent them itself. A form has no such header, so it needs one of the two. `origins` may call without cookies. `SameSite=Lax` stands behind all this, not in its place.

**What is written.** Plain JSON. What it has no word for has one fixed form there:

| Type | In JSON | |
|---|---|---|
| `Date`, `bigint`, `Uint8Array` | text: ISO 8601, digits, base64 | a line that a page shares has no `i64`, as TypeScript has none: it says `bigint`, and the handler says so: `new BigInt(row.id)`, `input.toI64()`. Neither is taken for the other by itself. In a line of Velt programs alone `i64` and `u64` are digits, too |
| `Set`, `Map` | a list, a list of pairs | |
| `NaN`, an endless number, a date that is none | nothing | the writer throws and names the field: JSON would make it `null`, where no one looks for one. `-0` arrives as 0 |

- **The server reads by the type,** which it has compiled in. It believes nothing that a caller says about the form.
- **A page has no types when it runs.** So each answer has the same outer form in its body, `{"v": …}`, and beside the data its shape, `{"v": …, "s": …}`, when the type isn't plain JSON
  already; it is made from the type when compiling. The outer form is never left out: an answer of the type `{ v: number; s: string }` would look like one. The page goes through the data by the shape. It isn't in the
  data, so nothing that somebody wrote can look like it. Inwards the page writes by the value, and no shape. An
  object with more fields than the type has goes out whole and is refused with 400, which in development names the field: better loud than a field that is dropped without a word.
- **A type that holds itself,** a shelf in a shelf, has a part with a number in the shape, which it names again.
- **Limits,** the same on all sides: 100 lists and objects in each other, 4,000 digits. What is written holds to them too, so nothing leaves that couldn't be read. A thing that holds itself ends there with an error.
  A server also makes no more than 100,000 things of one text, fields, things in lists and entries together, which is a thousand for each of the 100 KB that it takes: 1 MB of `{},{},` would be hundreds of MB of objects with
  many fields. A function that takes more (`largest`) gets more of them by the same measure.
- **What looks alike can't be told apart:** `Date | string`, a `Set` or a list, or `{ kind: "a"; at: Date } | { kind: "b"; at: string }`. That is a compile error with the field's name; `null` and `undefined` beside them are fine.
  So are `string[] | number[]`, `i32 | f64`, and objects that differ only further in, `{ p: { a?: number } } | { p: { b?: string } }`: who reads looks at the word of JSON and at an object's own fields. A
  field that only one has, or a given one, `kind: "a"`, tells them apart. A given text may stand beside any text, and not beside bytes, a date or digits: `"none"` is base64, too. The wire itself refuses them, so `useData` does too. In a Set, and in a Map's keys, a server doesn't read a `bigint`, a tuple or a struct yet.
- `useData` writes a page's data in the same way, by the same code, which lies below both. There an object of a class is no compile error, as a window may load one; it throws, with the field's name, when a
  server has to send it.

An error says of which kind it is beside the app's own `code`, so no code can be mistaken for `OutOfDate`. The caller overlooks fields that it doesn't know (`readTrusted`): a new server may say more to an old app. The server doesn't (`read`; the short name is the safe one).

**Another version.** Caller and server say theirs. A call that fits is served, however old the caller is. One that doesn't, or a name that is gone, is 409 when the versions differ: a page loads itself anew, an app says that there is
a new one. So: new fields are optional, and what means something else gets another name.

**A form without a script:** the same way, and then 303 to `next`; with something wrong in it the page is written again with what is wrong beside the fields, and only the fields in `refill` have their text again.

**A window, a phone:** `connectTo({ url, cookies })` once at the start. https, but for the machine itself. The cookies go to that address alone, also after a redirect, and are kept by the app in the system's place for secrets.

**In a test:** `await new TestAsker().as(users, ann).give(shelf, two).run(() => add({ … }))`: everything but the network.

## How others do it

| | Taken | Otherwise here |
|---|---|---|
| [SignalX](https://github.com/signalxjs/core/tree/main/packages/server) | most of it: `serverFn`, one object of options, one input, `authorize`, closed when nothing is said, middleware apart from who asks, addresses that stay, 409 for another version, `invalidates`, forms, the call that runs in place while a page is written | the type is the check, in place of a [schema](https://standardschema.dev); `authorize` can't be left out, and gives `who` its type (there `requirePrincipal(rq)`); the line stands apart from its answer, there the build makes the page's half out of the server's file; the name is written, there made of the file's; the handler gets the names that a component on a server has, there `rq` |
| [TanStack Start](https://tanstack.com/start/latest/docs/framework/react/guide/server-functions) | only what can be written down compiles; `Sec-Fetch-Site`, `Origin` | a function is a `GET` by default; its errors go to the caller |
| [Next.js](https://nextjs.org/docs/app/guides/data-security) | its advice: an action can be reached by anybody, whoever shows it; give back only what is shown | what a function closes over is sent to the page and back, encrypted. Here nothing is closed over |
| [SvelteKit](https://svelte.dev/docs/kit/remote-functions) | a form's `issues` by field, fields that aren't sent back; a check has to be there or be waived by a word | four kinds of function; ours are two. There fields are sent back unless they are marked, here only the marked ones |
| [SolidStart](https://docs.solidjs.com/solid-start/v1/building-your-application/data-mutation) | what was changed is asked for anew by its key | all that a page shows is asked for again if nothing is said; `"use server"` inside any function |
| [Blazor](https://learn.microsoft.com/en-us/aspnet/core/blazor/call-web-api) | what there is stands apart, an interface; on the server itself no way over the network | the author writes both sides of it, the calls as well |
| [ts-rest](https://ts-rest.com/contract/overview) | the agreement first, one file for both sides; a missing answer is seen | it is about addresses, methods and status codes of an interface that others use too; it is there that all answers stand in one object, as in `handlers` |
| [oRPC](https://orpc.dev/docs/contract-first/define-contract) | what is agreed is written first, without any code; it is implemented elsewhere | a schema for what goes in and out. It can also say which errors there are; here what is to be expected belongs into the answer's type, `Book \| "taken"` |
| [tRPC](https://trpc.io/docs/server/authorization) | who asks is narrowed by the type, from "somebody or nobody" to "somebody" | [an unexpected error's text](https://trpc.io/docs/server/error-handling) reaches the caller unless one changes that |

The order of the checks for another site follows [OWASP's sheet](https://cheatsheetseries.owasp.org/cheatsheets/Cross-Site_Request_Forgery_Prevention_Cheat_Sheet.html).

## Later, and what keeps the way open

- **Answers in parts, and ones that stay open:** packages of their own below `velvet/rpc`, with a kind of function each. `gone` is there already.
- **Files in a form:** a type that travels only inwards.
- **Answers that a browser or a server between keeps:** a kind of function that is read with `GET` and may change nothing.
- **The new data in the answer to a change,** in place of asking again: `invalidates` has the keys.
- **A server's function called by another server:** `connectTo` is one server for a program; that needs more than one.

## Steps

1. What is written: both ways, for every type, with the same cases for the page's script. 2. The server's way from the table above, a test for each line. 3. `velvet/session`. 4. The call from a page and from a window, `OutOfDate`,
`invalidates`. 5. Forms, with and without a script. 6. The example: a small app with signing in, a list and a form over a database, as a page and as a window over one server. Somebody who didn't write it tries to break in, before anyone relies on it.

## Open

1. **A brake for signing in.** `middleware` has what one needs, the caller's address and how it ended; the counting is the app's. The example will show one; whether it belongs into the package is seen then.
2. **`useData` with a `Date`** doesn't compile until the core writes as the calls do.
