# The shelf in a window

The same shelf as `apps/shelf`, in a window: the same lines (`shelf/lines`), the same server, no page between. Signing in, the list with its filter,
a new book, lending one and taking it back, signing out.

```
SHELF=http://localhost:3000 velt run      # with the shelf's server running there
```

**It doesn't build yet.** The compiler that this repository is pinned to refuses a window's program that both edits a text (`model` on an `<input>`)
and calls a server: six lines of `src/shelf.velt` are refused, all of that one kind. Nothing here goes round it: it is written as it is meant, and
waits for the compiler.

## What is whose

- `src/shelf.velt`: the window's components. A form is `useForm(c, line)` as on the page, sent with what stands in the window's own fields
  (`signing.send({ name, password })`), and says what the server found in the same words: `issue`, `error`, `done`.
- `src/main.velt`: where the server is (`connectTo`), and the window.

## What a window does otherwise

- **Nothing leads on by itself.** On a page a form that went well goes to the next page; here the window sees `done` and shows what comes next.
- **The list is asked for by the window:** at first, when the filter is another, and after each change that went well.
- **No network** is said as that, beside what was being done, and not as an error of the app.
- **Who is signed in** the window knows from signing in alone, until it closes: it keeps no cookie between two starts. A place of the system's for
  secrets is what would keep one; there is none to ask yet.
