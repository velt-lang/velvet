# The shelf

A small whole app: people sign in, see the books of a shelf, add one, lend one to somebody else and take it back. It is the example of forms and
server functions, written as somebody who uses the framework would write it: nothing here reaches into the repository around it.

Every step works in a browser whose scripts are off. A form is sent by the browser itself, the server answers with the next page (303) or with the
same page again and what was wrong (422).

```
velt install
velt test                                   # 49 tests, none needs a network
SHELF_PEOPLE="ann:a-long-password ben:another-one" velt run src/server/main.velt
```

then `http://localhost:3000`. What the program reads from its surroundings stands at the top of `src/server/main.velt`.

`SHELF_PEOPLE` is for trying alone: a password on a command line stays in the shell's history and in the list of what runs on the machine. People
with passwords of their own come with the database, and with a page to join.

**`package.velt` is the one file written for this repository.** `"workspace"` as a version means "the package of that name beside me"; in a folder
of your own each of those lines names the framework's version, `"velvet/web": "0.7.0"`, and so does `version`. Velt's server is named by a commit
because it is in no registry before Velt 0.7.0; after that it is a version too.

**What it doesn't have yet:** the shelf is kept in memory and begins anew with each start (`src/server/store.velt` is the one file that changes when
it goes into a database); there is no window beside it. There is no router either: two pages are told apart
by hand in `src/server/site.velt`, which shows how little is needed; a third page is the moment for `velvet/web/router`.

## How it looks

`public/shelf.css`, an ordinary stylesheet: no bundler, no plugin, nothing made by a program. The server reads it once when it starts and hands it
out at `/shelf.css` (`SHELF_FILES` names another folder than `public`); after a change to it the server is started again. What is wrong with a
field has its place beside the field also while it says nothing, so that no button moves under the mouse that presses it.

## With the page's script

Every step works without a script, and is pleasanter with one: what is wrong is said while one types, a form is sent without the page being
loaded anew, and the list is asked for again by itself. The same components do both: `src/lines.ts` and `src/pages.tsx` are one source for the
server and for the script, which begins in `page/start.ts` and makes alive what the server wrote.

The server hands out `shelf.js` when the folder of files has one, and writes its tag into the pages then. The tag names the script with a sum
of its content, so a browser keeps it for good and never runs an old one over a newer server's page. Making that file is the one thing this
folder can't do by itself yet: the compiler that this repository is pinned to builds no script for a browser, so the repository has a stand-in
(`scripts/web/shelf-script.mjs` fills a folder with the stylesheet and the script; `SHELF_FILES` names it).

## To another machine

`velt pack web` makes one archive for a machine with Linux: the program, `public/`, the licences, and `START.txt`, which says what the server has to
be given there (`app.config.velt` names it, in words). **A file in `public/` can be read by everybody.** What is the server's alone goes into `assets/`:
nobody is handed a file from there. No key, no password and no database goes along: the packer takes nothing that lies elsewhere, and stops where it
finds one among those files. (`velt pack` comes with a later Velt than the pinned one; until then it is started by its file, as
`scripts/web/shelf-packed.sh` does.)

## The order in which it was written

1. **The lines** (`src/lines.ts`): every function of the server as one line with the type of what goes in and what comes out, and the rules a type
   can't say (`bookRules`). The page and the server both import this file, and it imports nothing of the server.
2. **The store** (`src/server/store.velt`) with its tests: people, books, who has which. No request, no session: plain calls. A filter is a text and
   nothing else; `%` and `_` in it find themselves.
3. **Passwords** (`src/server/passwords.velt`), two functions and a file of their own, tested against published vectors.
4. **Who it is** (`src/server/users.velt`): the session and what `users.signedIn` means.
5. **The answers** (`src/server/answers.velt`): for each line who may call it (`authorize`), what a caller may do to this very thing (`allows`), the
   rules again (`check`), and what is done. Tested by hand-made requests before any page existed.
6. **The pages** (`src/pages.tsx`): components with `useForm` for each form and `useData` for the list. They ask the server's functions as if those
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
  before it (`SHELF_PROXIES`), or every caller seems to come from the same place. One too many is worse: then anybody writes the address they come
  from themselves, and is new to the brake with every call.
- **Passwords.** Kept as PBKDF2-HMAC-SHA-256 with 600,000 rounds and a salt for each; compared in a time that doesn't depend on where they differ.
  A name that doesn't exist takes as long as a wrong password, and both get the same sentence.
- **Guessing.** A try is counted before the password is looked at, three ways: by where it comes from (an address of IPv6 by its first 64 bits), by
  the name from that place, and, far later, by the name alone. Three misses are free, then each doubles a wait, five minutes at most. Who signs in
  rightly takes back that one try, never what the place missed before: that only ages. Who misses in somebody's name from many places can still make
  that name wait for everybody new; a browser in which that person signed in before is known by a cookie of its own and isn't held by it, nor by what others at its address miss: it is
  counted by itself alone, three free misses and then the same waits, and ten browsers for each name are remembered; an eleventh waits
  while all ten have misses. Who has a copy of the cookie can keep that one browser waiting, and no other. For another name than its own
  the cookie is worth nothing, so collecting them gives nobody more tries; with a new password the old ones are worth nothing either. When a table of the brake holds nothing but places that wait, those of one network (an IPv4 /24, an IPv6 /48) become
  one line: a flood from one block of addresses is braked as one caller. That is
  as far as it goes: the cookie opens nothing, and a person in a new browser waits with the strangers until they stop.
- **Work.** A password costs a core for a moment. Four are compared at one time and no more; who comes then is told to come again, and the rest of
  the shelf goes on answering. One of the four is kept for browsers that signed in before.
- **What this doesn't solve.** Somebody with very many addresses can keep signing in closed for browsers that have never signed in here, while
  browsers that have still get in. Nothing in an app tells such a flood from its people: what stands before the server, a proxy or the host, has to
  help there.
- **The session.** A new one at each signing in; the cookie is `HttpOnly`, `Secure` (but at http://localhost), `SameSite=Lax` and signed with `SHELF_KEYS`. Without that
  variable the key lasts for one run and everybody is signed out at the next start: set it, with at least 32 bytes of chance each, the first signs.
  The cookie holds an id of a list that the server keeps: signing out ends it at once, also for a copy of the cookie; it ends by itself after two
  weeks, on the server too; and a person has ten at a time, the oldest goes with the eleventh.
- **How much.** Nothing bounds how many books one person adds: an example keeps them in memory, and whoever may sign in can fill it. Give each
  person a number of them, or the shelf a size, before strangers get accounts.
- **What somebody typed** goes back into a page as a text, never as markup, and a password goes back nowhere: only the fields a function names in
  `refill` are filled in again.
- **What a page says of itself:** `nosniff`, no frames, and a referrer for our own pages alone. A page of somebody signed in is private and no cache
  between keeps it.
- **HTTPS** is the business of the server that stands before this one. `SHELF_KNOWN` is the address that people see, with its https:
  only where it is http://localhost the cookies aren't `Secure`, so that one can sign in on one's own machine in Safari too.

## Checks

`velt test` in this folder; in the repository also `scripts/web/shelf-walk.sh`, which builds the program, starts it and walks through it in a browser
without scripts.
