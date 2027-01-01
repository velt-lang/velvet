# L16: velvet/rpc and velvet/session

**Goal.** A function on a server is called from a page, a window or a phone as if it stood beside the caller, and whoever isn't meant to call it can't. What is decided and why:
[E39](../epics/E39-server-functions.md).

**Folders:** `packages/rpc`, `packages/session`. **Uses** `velvet/core`, and std's `velt/crypto`. **Check:** `scripts/quick.sh rpc session`.

## What is there

The types, frozen, and `common/types/rpc`: what compiles, seventeen programs that don't, and a component for `tsc` with the file of lines that the server has. Written already: `travels` (what can't go over the
network, or couldn't be told apart there, is a compile error with the field that has it), and the lines. Bodies that say `stub: lane rpc` or `stub: lane session` are yours;
those that say `lane forms` are L17's.

## What to do

1. **What is written:** the writer and the reader by the type, generated as `travels` is; the shape, generated too; for a page a reader by the shape and a writer by the value. The table in E39, "What is written". It lies below
   `velvet/core` and `velvet/rpc`, as `useData` has it as well. The shape is JSON itself, so a page needs no parser for it. One list of cases, read by both sides: each value there and back, and each wrong text with the
   error it gives. The reader takes nothing that the type doesn't have, stops at a depth, and never makes an object of a class. Among the cases: a field `__proto__`, at the top and further in; lists in lists, 100,000 deep; an object with
   100,000 names; the same name twice; a number too large for its type; half a surrogate pair; `NaN` in the third thing of a list; an answer of the type `{ v: number; s: string }`, alone and in a `useData`; a tree; a `Record` with a key `__proto__` that has a date.
2. **The server's way** (`src/app.velt`): the table in E39, "What happens to a call", in that order. A test for each line, and one that a stranger's bytes are read by nobody before `authorize`.
   What `handle` gives reads what was sent itself, as only it knows the type: `Handled` gets the members for it.
3. **Whose call it is:** `within` and `answer` run in an `AsyncLocalStorage`, which holds the asker, with its `gone`: a page that ends early stops the calls made in place. A constant of the module that is no variable (rule 8). Two pages written at once, each with a slow function, never see each other's user.
   `answer` makes a `Last` and ends it, on every way out (rule 9).
4. **`velvet/session`:** the cookie's text, HMAC, several keys, the session's name and the time in it, `__Host-` with `secure`, comparing in constant time; a key that is too short throws at the first use. `People.of` finds a user once for a `Last`: an `Injectable` of it, and no
   table beside it.
5. **The call** (`src/ask.velt`): inside of `within`, or of a call that is being answered, the function runs in place, found by its name in the app's list, through the same checks; one that isn't there is an error that names it. The table
   holds answers of many types, so what is found there is cast once, in one file, and checked when it runs: two lines with one name and different types give an error and never a wrong value. The answer stands in the app's
   table and not in the line: two apps in one program would share it. **The answer in place is a copy by the type.** Two tests: a component changes the list that it got, and the next call has the server's as it was; a row has a field that
   the type hasn't, and the component's thing doesn't have it. A break for each. Elsewhere it goes to `connectTo`'s address,
   with the cookies, with patience; without an address an error, never a request to oneself. A page has a half of its own in TypeScript, `browser/ask.ts`, by a `#name` inside of the package: both export the same names. `OutOfDate`, `Unreachable`.
   `invalidates`: the loads in `Last.loads` whose key begins so are refreshed, for a page and for a window.
6. **`TestAsker`,** and with it a page in the README for whoever writes functions.

**Common apps:** a new one, `calls`: a list, a change that has it asked for again, an error that was meant for the caller and one that wasn't, a stranger who may not. The same steps for a page
and a window, against the same small server.

**Budget:** a page that calls pays for `call`, the reader and the errors: 2 KB. A call without anything to do on the server costs less than a small page. Both go into `common/budgets.txt` when they are first measured.

## Traps

- The functions are for everybody on the network, whatever the page shows. A test that goes through the page alone proves nothing: send by hand as well.
- `JSON.stringify` writes what an object has, also what its type doesn't: a row of a database with a password's hash in it. The writer goes by the type. Test that.
- A page's reader puts what it made into the object that `JSON.parse` gave. A key `__proto__` is set with `defineProperty`, or it changes what the object is.
- Lines, answers and the app are constants that all threads read. So every field of theirs is `readonly`; the table by name is filled once, in the constructor of `ServerApp`, and never after; and a line's `route` and `action` are read when
  the server starts, as `handle` does. `useForm` reads the `action` once for each form of a page, in the setup, which on a server runs for every request; never for each field.
- `X-Forwarded-For` is written by whoever sends: only the last `proxies` names of it are ours. Without `proxies` it isn't read at all.
- What several requests share, a count for a brake on signing in, is made with `shared(…)`: requests run on several threads.
- An error's text is a leak: the stack, a file's path, a query. Look at the whole answer in the test, headers too.
- `Origin: null` is somebody else's, and `https://books.example.evil.example` begins like ours. Whole origins are compared.
- An answer that was given isn't kept anywhere between: `Cache-Control: no-store`.
- A redirect to another host must not get the cookies.
- A constant that holds a closure is asked for by all threads. `connectTo`'s address is read out of its lock first and used afterwards.
- `next` is an open door when it is written as it comes. `ownPath` of `velvet/core` is the one check: use what it gives and not what it was given. A form has a field `next` sooner or later, and one inside of it: that is asked again.
- `"books"` and `["books"]` are two keys in `Last.loads`, and one for `invalidates`. A step of `calls` has both.
- What a page takes in, `src/lib.velt` and the lines, takes nothing of `velvet/session` in, not even a constant. Only `velvet/rpc/server` does.
- `keyof` in the type of the options keeps the checker from finding the others: that is why `check` is given an object with a method, and `refill` is a list of texts, whose names `handleForm` looks at when the server starts.
