# L17: forms, and a small whole app

**Goal.** A form that works before the page's script is there and is pleasant once it is; and one app, small and whole, that shows how signing in, a list, a form and a database go together:
as a page and as a window, over one server. It is what somebody copies who begins, so what is unsafe in it is unsafe in many apps.

**Folders:** `packages/rpc/src/form.velt` with `packages/rpc/browser`, and `apps/shelf`, `apps/shelf-window`. **Uses** the framework's packages, `velt/net/http/server` and `velt/db/sqlite`. **Check:** `scripts/quick.sh rpc`,
`scripts/dev.sh test shelf`. What is decided: [E39](../epics/E39-server-functions.md). [L16](L16-rpc.md) writes the way over the network; until it is there, `TestAsker`'s place is taken by a function in the test.

## What is there

The types of `useForm`, `FormState` and `serverForm`, with a component for both checkers in `common/types/rpc`. Bodies that say `stub: lane forms` are yours.

## What to do

1. **The state of a form** (`src/form.velt`): `field`, `issue`, `error`, `pending`, `result`, `send`. It knows no target. Sent twice in a row, the second waits for nothing: while one is under way there is no other.
2. **A form's fields to a value of the type** (generated, beside L16's reader): texts; numbers, dates and ticks out of their text; a name that is there more than once is a list. An empty text for a number is "missing", not 0. A type with an
   object in it doesn't compile for a form.
3. **Without a script:** `answer` with a `page`: 303 to `next` when it went well; otherwise the page of the form is written again with status 422 and what was wrong, and `useForm` finds it there. Only the fields in `refill` have their text.
   Which page it was stands in the request's `Referer`, a whole address: its origin is compared with ours first, then `ownPath` is asked for what stands behind it.
4. **When the script comes** while somebody types: what stands in the fields stays (`form` in the common apps has the way). A form that the browser has sent already isn't sent again.
5. **In a window:** `send(input)`, with the same `issue` and `error`.
6. **The app.** A shelf of books that people lend each other:
   - `apps/shelf`: the server and its page. Sign in and out, the list with a filter, a form to add a book, lending one and taking it back. A table for people, books, and who has which; the schema in a file of its own, made at the first start.
   - `apps/shelf-window`: the same over the same server, in a window for a Mac, Windows and Linux: `connectTo`, the cookie in the system's place for secrets, "no network" said where it belongs.
   - The lines, and what both show without a tag of their own, come from one package, `packages` of the example's own or a copy; a file of it never names one of the server's.
   - Passwords by PBKDF2-HMAC-SHA-256, 600,000 rounds and a salt for each, made of std's HMAC, behind two functions `hashPassword` and `verifyPassword` in a file of their own, as std will have them (Argon2id): then
     it is another import; and tested against the vectors of RFC 7914; it takes a moment, so it goes to a thread; an unknown name takes as long as a wrong password; a new session at each signing in; a wait after misses, by a `middleware`: counted by the caller's address and by
     the name, before the function runs and not after, and taken back when it went well. For a name it is a wait that grows and never a lock, or anybody could lock somebody else out. A test sends a hundred at the same moment.
   - Somebody may take back only what they lent: `allows`, with a test that tries it by hand for another one's book.
7. **How it looks:** ordinary `.css` files, no bundler and no plugin. The example takes Tailwind by its own program, which needs no Node: in development the server starts it from the app's own code, with a list of arguments and never a
   line for a shell, once, and it ends with the server; for a release it is run once before the build. Nothing of it stands in `package.velt`, which starts no program. Its version and the sum of its file are written down, and checked before it is run.
8. **A page to read** in `apps/shelf/README.md`: the order in which one writes such an app, and what to think of before others may reach it.

**Common apps:** `form`, and a new one, `send`: a field that is wrong, one that is right, sent, the answer there; the same steps with the script and without.

**Budget:** a page with one form pays 1.5 KB more than one that only calls. Both of the app's programs start and show their first list in the time that `common/budgets.txt` gives a small page and a small window.

## Traps

- What `check` said in the page is comfort. The server's word counts: every test of a form also sends by hand, with fields that the form doesn't have.
- `refill` and a password: the field that wasn't named must not be anywhere in the answer. Look for its text in the whole of it.
- What somebody typed goes back into the page as a text, never as HTML. Try `"><script>`.
- A form that signs in is a target of its own: another site could sign somebody in as its own user. The rule in E39, "From where", holds for it too.
- A name that is taken and a name that doesn't exist give a stranger different answers in many apps. Here signing in says one sentence for both.
- Class names that are put together from pieces aren't found by Tailwind's program: write them whole.
- SQL with values by `?` alone. A filter's text has `%` and `_` in it sooner or later.
- An app imports no file by a path out of its folder (`docs/layers.md`, rule 5), and names Velvet by version.
