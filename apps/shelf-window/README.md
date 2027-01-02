# The shelf in a window

The same shelf as `apps/shelf`, in a window: the same lines (`shelf/lines`), the same server, no page between. Signing in, the list with its filter,
a new book, lending one and taking it back, signing out. Three tabs; on a phone a book comes over the list, on a tablet and a desk it stands beside it.
No line of it asks which of them it is on.

```
SHELF=http://localhost:3000 velt run      # with the shelf's server running there
```

## What is whose

- `src/shelf.velt`: the table of pages (`tab`, `list`, `page`), and that somebody has to sign in first. `src/routes.velt`: their places.
- `src/books.velt`, `book.velt`, `new-book.velt`, `me.velt`, `sign-in.velt`: a page each. A form is `useForm(c, line)` as on the page, its fields
  have its models, and it says what the server found in the same words: `shown`, `error`, `done`.
- `src/session.velt`: who is signed in, and that something has changed. It ends with the session, and all pages with it.
- `src/main.velt`: where the server is (`connectTo`), and the window.

## What a window does otherwise

- **Nothing leads on by itself.** On a page a form that went well goes to the next page; here a page watches `done` and says where to.
- **The list is asked for by who shows it:** at first, when the filter is another, and after each change that went well.
- **No network** is said as that, beside what was being done, and not as an error of the app.
- **Who is signed in** the window knows from signing in alone, until it closes: it keeps no cookie between two starts. A place of the system's for
  secrets is what would keep one; there is none to ask yet.

## Checks

`scripts/shelf-window-walk.sh` in the repository builds the shelf's server and a walk through this window ([`tools/walk.velt`](tools/walk.velt)), and runs
the one over the other, as large as a phone, a tablet and a desk, without a screen but with a graphics adapter (one in software will do): a wrong password and the right one, a book, lending it
and taking it back, finding, somebody else who signs in, a server that was started anew, and at last none at all.
