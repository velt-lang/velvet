# The shelf

A small whole app: people sign in, see the books of a shelf, add one, lend one to somebody else and take it back. It is the example of forms and
server functions, written as somebody who uses the framework would write it: nothing here reaches into the repository around it.

Every step works in a browser whose scripts are off. A form is sent by the browser itself, the server answers with the next page (303) or with the
same page again and what was wrong (422).

```
velt install
velt test                                   # 28 tests, none needs a network
SHELF_PEOPLE="ann:a-long-password ben:another-one" velt run src/server/main.velt
```

then `http://localhost:3000`. What the program reads from its surroundings stands at the top of `src/server/main.velt`.

`SHELF_PEOPLE` is for trying alone: a password on a command line stays in the shell's history and in the list of what runs on the machine. People
with passwords of their own come with the database, and with a page to join.

**`package.velt` is the one file written for this repository.** `"workspace"` as a version means "the package of that name beside me"; in a folder
of your own each of those lines names the framework's version, `"velvet/web": "0.7.0"`, and so does `version`. Velt's server is named by a commit
because it is in no registry before Velt 0.7.0; after that it is a version too.

**What it doesn't have yet:** the shelf is kept in memory and begins anew with each start (`src/server/store.velt` is the one file that changes when
it goes into a database); there is no page's script and no window beside it. There is no router either: two pages are told apart
by hand in `src/server/site.velt`, which shows how little is needed; a third page is the moment for `velvet/web/router`.

## How it looks

`public/shelf.css`, an ordinary stylesheet: no bundler, no plugin, nothing made by a program. The server reads it once when it starts and hands it
out at `/shelf.css` (`SHELF_FILES` names another folder than `public`); after a change to it the server is started again. What is wrong with a
field has its place beside the field also while it says nothing, so that no button moves under the mouse that presses it.

## The order in which it was written

1. **The lines** (`src/lines.velt`): every function of the server as one line with the type of what goes in and what comes out, and the rules a type
   can't say (`bookRules`). The page and the server both import this file, and it imports nothing of the server.
2. **The store** (`src/server/store.velt`) with its tests: people, books, who has which. No request, no session: plain calls. A filter is a text and
   nothing else; `%` and `_` in it find themselves.
3. **Passwords** (`src/server/passwords.velt`), two functions and a file of their own, tested against published vectors.
4. **Who it is** (`src/server/users.velt`): the session and what `users.signedIn` means.
5. **The answers** (`src/server/answers.velt`): for each line who may call it (`authorize`), what a caller may do to this very thing (`allows`), the
   rules again (`check`), and what is done. Tested by hand-made requests before any page existed.
6. **The pages** (`src/pages.velt`): components with `useForm` for each form and `useData` for the list. They ask the server's functions as if those
   stood there.
7. **The site** (`src/server/site.velt`): which address is which page, who is led where, and the headers of every page.
8. **The stylesheet** (`public/shelf.css`), when every step worked without it.
9. **The main program** (`src/server/main.velt`) last: it reads the surroundings and listens. The app (`createServerApp`) is a constant of the module.

The tests came in the same order, and each was seen failing once (`mutations.txt`).

## Before others may reach it

- **The server's word counts.** What the page checked is comfort for the one who types. Every rule is asked again on the server, and the tests send
  by hand what no form of ours would: fields that don't exist, a book that is somebody else's.
- **Who may, and to what.** `authorize` says who may call a function at all; `allows` says whether this caller may do it to this book. Taking back
  a book that another one lent is refused, and a test tries it.
- **From where.** A form is taken only from a page of our own address (`SHELF_KNOWN`); that holds for signing in too, or another site could sign
  somebody in as its own user. Say the address by which people reach the server, not the one it listens on, and how many servers of your own stand
  before it (`SHELF_PROXIES`), or every caller seems to come from the same place.
- **Passwords.** Kept as PBKDF2-HMAC-SHA-256 with 600,000 rounds and a salt for each; compared in a time that doesn't depend on where they differ.
  A name that doesn't exist takes as long as a wrong password, and both get the same sentence.
- **Guessing.** After three misses a caller waits, longer each time, counted by where they call from and by the name they try, before the password
  is looked at. For a name it is a wait and never a lock: otherwise anybody could lock somebody else out.
- **The session.** A new one at each signing in; the cookie is `HttpOnly`, `Secure`, `SameSite=Lax` and signed with `SHELF_KEYS`. Without that
  variable the key lasts for one run and everybody is signed out at the next start: set it, with at least 32 bytes of chance each, the first signs.
- **What somebody typed** goes back into a page as a text, never as markup, and a password goes back nowhere: only the fields a function names in
  `refill` are filled in again.
- **What a page says of itself:** `nosniff`, no frames, and a referrer for our own pages alone. A page of somebody signed in is private and no cache
  between keeps it.
- **HTTPS** is the business of the server that stands before this one. `Secure` cookies reach `http://localhost` and nothing else without it.

## Checks

`velt test` in this folder; in the repository also `scripts/web/shelf-walk.sh`, which builds the program, starts it and walks through it in a browser
without scripts.
