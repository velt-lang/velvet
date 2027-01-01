# L16: velvet/rpc and velvet/session

**Goal.** A function on a server is called from a page, a window or a phone as if it stood beside the caller, and whoever isn't meant to call it can't. What is decided and why:
[E39](../epics/E39-server-functions.md).

**Folders:** `packages/rpc`, `packages/session`. **Uses** `velvet/core`, and std's `velt/crypto`. **Check:** `scripts/quick.sh rpc session`.

## What is there

The types, frozen, and `common/types/rpc`: what compiles, seventeen programs that don't, and a component for `tsc` with the file of lines that the server has. Written already: `travels` (what can't go over the
network, or couldn't be told apart there, is a compile error with the field that has it), and the lines. Bodies that say `stub: lane rpc` or `stub: lane session` are yours;
those that say `lane forms` are L17's.

## What to do

1. **What is written: done,** `velvet/core/wire` (`packages/core/src/wire`, of this lane, and it names nothing else of the core). `read<T>` for whatever anybody sent,
   `readTrusted<T>` for an answer of one's own server alone, which may be newer and have more fields; `write<T>`, and `writeShaped<T>` for a page; `copy` for an answer in place. `packages/core/browser/wire.ts` is a page's half. `tests/wire-cases.json` has the values that both sides read; wrong texts and their errors are in `tests/wire.test.velt`.
   What the types allow and a value can't be, throws a `WireError` with the field's name.
2. **The server's way: done but for forms.** `app.velt` is the way in over the network, `from.velt` and `body.velt` what it asks of a request, `run.velt` one call with its middleware, its time and its errors, `handle.velt` who may, the type,
   `check`, `allows` and the handler, `told.velt` an error on its way. An answer is `{"v": …, "s": …, "k": […]}`, `k` the keys that are another now, as texts; an error `{"e": …}`. The caller's version stands in the header `x-velvet-rpc`, which is the sign, too, that no form sent it.
   A form that comes without a script gets 415 until L17 is there: `next` and `refill` are read by nobody yet.
3. **Whose call it is: done.** `here.velt` has the asker in an `AsyncLocalStorage`; `within` and `answer` run in it. `answer` makes a `Last` and ends it when the function has really ended, which may be after the caller was told that it took too long.
4. **`velvet/session`: done.** The cookie's text is in `signed.velt`: when it ends, what it holds (written by `velvet/core/wire`), and the signature of both with the cookie's whole name. Nothing of it is looked at before the signature is right.
   `People.of` finds a user once for a `Last`; `People.set` says who it is after signing in or out. In the server's way call `set` nowhere: only the app knows.
5. **The call: done.** `ask.velt`: in place inside of `within` or of a call that is being answered (`here.velt`), elsewhere over the network (`network.velt`, `connect.velt`, and `jar.velt` with the cookies). A page
   has `browser/ask.ts`. An answer that isn't the app's, a redirect too, is `Unreachable`; nothing is sent a second time by itself. `invalidates`: the server writes each key beside the answer as the text that `refreshLoads` takes (`"k"`; a list as
   its JSON, none for null), and the caller gives them to it once the answer is read and before whoever called goes on. A program that is a server too refreshes nothing, and a call in place doesn't either. The page's
   version comes from the server that wrote it (`__ui.version`, a `Shell`'s `version` in `velvet/web/ssr`).
6. **`TestAsker`: done** (`testing.velt`). Whoever writes functions reads `packages/rpc/README.md`: keep it true when something here changes.

**Common apps:** `calls`: a list, a change that has it asked for again, an error that was meant for the caller and one that wasn't, a stranger who may not. Its lines are
`common/apps/lines.ts`, the answers `common/server/answers.velt`; another app's functions go into the same two. A page has it in every way it runs: `common/page/run.mjs` gives each request for `/rpc/…` to the
server's program, which answers it with `app.answer` and writes its pages inside of `app.within`. **Left:** the same steps in a window, whose server has to be reached over the network.

**Budget:** a page that calls pays for `call`, the reader and the errors: 2 KB, `calls script KB` in `common/budgets.txt`, measured as what `common/bench/called.tsx` weighs more than the same app with its
functions in it (1.54 KB at first). A call without anything to do on the server costs less than a small page: not measured yet, as a program with pages and functions in it has no release build with the pinned compiler (`docs/framework/red.txt`). Reading what was sent is the largest single part of a small call (`packages/rpc/bench/answer.velt`), a third of it: it makes a tree of the whole JSON and
then the things out of the tree, and a list's or an object's names are looked up in it one by one. To be looked at when the lane is through: reading straight into the things needs a reader of JSON that std doesn't give outside yet.

## Traps

- The functions are for everybody on the network, whatever the page shows. A test that goes through the page alone proves nothing: send by hand as well.
- `JSON.stringify` writes what an object has, also what its type doesn't: a row of a database with a password's hash in it. The writer goes by the type. Test that.
- A page's reader puts what it made into the object that `JSON.parse` gave, under names which that has of its own. Any other object that gets a name from outside changes what it is by `__proto__`.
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
