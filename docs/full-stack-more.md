# A whole app, the second part

From [the first part](full-stack.md)'s app of step 5 to what stands before others may reach it. Nothing here is a new program: the code is the
shelf's, [`apps/shelf`](../apps/shelf).

## 6. Before others may reach it

*After this step you know what the app of step 5 already withstands, and what it still needs before a stranger gets its address.*

What it has, because the pieces have it:

- **The server's word counts.** Every rule is asked again on the server, `authorize` and `allows` are asked for every call, and a form is taken only
  from a page of the address that `known` names in `src/server.velt`. Say there the address by which people reach the server, not the one it listens
  on; with servers of your own before it, say how many (`proxies`).
- **The cookie** is `HttpOnly`, `Secure` and `SameSite`, and signed. Set `BOOKS_KEY`, 32 bytes of chance: without it everybody is signed out at each
  start. `keys` gives a list, the first signs and all are taken: a key is changed by putting the new one before the old. HTTPS is the business of
  the server that stands before this one.
- **What somebody typed** goes back into a page as a text, never as markup; a password goes back nowhere.

What it lacks, and where the shelf shows it:

- **A brake.** Nothing slows somebody who tries a thousand passwords. The shelf has a brake that no package has, so copy it as you did `passwords.velt`, here two
  files: [`brake.velt`](../apps/shelf/src/server/brake.velt) and [`place.velt`](../apps/shelf/src/server/place.velt), into `src`. In `src/server.velt` import `Brake` and `brakeOn` from
  `./brake`, and give `createServerApp` one more line: `middleware: [brakeOn("people/sign-in", new Brake(), () => false)]`. Some tries from one place are free. Then
  it answers 429 and says how long to wait, twice as long each time, before anybody has looked at the password.
  That counts places alone. Who tries one name from many places is told by the name: in the shelf that is the first line of `signIn`
  (`enterName` in [`answers.velt`](../apps/shelf/src/server/answers.velt)). There a browser that has signed in before is known too, which is what `isKnown` stands for in place of `() => false`.
- **Work.** A password costs a core for a moment: [`gate.velt`](../apps/shelf/src/server/gate.velt) compares a few at one time and tells the rest
  to come again.
- **An end for a session** that nobody signed out of, and a number of them for each person: [`store.velt`](../apps/shelf/src/server/store.velt).
- **What a page says of itself**, `nosniff`, no frames: `guarded` in [`site.velt`](../apps/shelf/src/server/site.velt).
- **How much.** Nothing bounds how many books one person adds.

The whole list, with what none of it solves: [the shelf's README](../apps/shelf/README.md), "Before others may reach it".

## 7. The page's script

*After this step you know what the script adds to a page that works without it, and what must never be in it.*

Nothing was written for it: since step 1 the same components are the server's page and the script's, and every step above was tried both ways. With
the script a rule speaks when a field is left, a form is sent in place, and what an answer `invalidates` is asked for again; after signing in the
browser loads a whole new page all the same, so that nothing of a stranger's page stays.

The script is made of what `src/app.velt` imports, so that file's imports are the border: `books.velt` and `people.velt` hold lines, types and
rules, and nothing of a server. The answers, the store and the passwords are imported by `src/server.velt` alone. A secret in a file of lines would be
in every browser.

A browser keeps a script. The shelf names its script with a sum of its content (`/shelf.js?v=…`), so an old one never runs over a newer server's
page: `SCRIPT` and `VERSION` in [`main.velt`](../apps/shelf/src/server/main.velt).

## 8. The whole: the shelf

*After this step you can read an app of this kind that is written to the end.*

[`apps/shelf`](../apps/shelf) is this app grown up: books are lent and taken back, a list is filtered by the address (`/?q=`), and all of step 6
is there. Its README says in which order it was written, which is the order of this page. Read it with its tests beside it: they send by hand what
no form of ours would, as a stranger, as somebody else, and a hundred at the same moment.

[`apps/shelf-window`](../apps/shelf-window) is the same shelf in a window, over the same lines and the same server: `connectTo` says once where that
is, and a form is sent with `send` and says what is wrong in the same words as on the page.

## 8. What comes

- **A database.** What is kept is lost at each start. `src/store.velt` is the one file that changes; the test of the answers stays as it is, and one
  that makes a `new Store()` needs an empty database each time.
- **Passwords from Velt's std,** `hashPassword` and `verifyPassword` of `velt/crypto`: `passwords.velt` goes, one import changes.
- **A page to join,** so that nobody's password stands in `BOOKS_PEOPLE`.
