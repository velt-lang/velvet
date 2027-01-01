# L10: the web shop

**Goal.** An app as somebody who uses the framework would write it, large enough to find what is missing: pages by address, a list with a filter, one thing with its reviews
that come late, a basket shared by all, an order with a form, an account.

**Folder:** `apps/shop`. **Uses** the framework's packages alone, so that a small clone has all it needs. **Check:** `scripts/dev.sh test shop`.

## What is there

**For a page and a server both** (no import of Velt's own modules, none of a server's: `tests/shared.test.velt` holds that until the page's script is
built from these files): the addresses (`src/routes.velt`); what a book is and the interface behind which the books are (`src/catalogue.velt`: nobody
has them by default, who has them is said where the app starts); the basket, a store, and what a browser keeps of it (`src/basket.velt`: ids and counts
in a cookie; names and prices are the shop's to say); the pages (`src/pages.velt`: the list with its search, one book with reviews that come late, the
basket with its form, 404); which address has which page (`src/site.velt`); `src/money.velt`.

**A server's alone:** the books in memory, which wait as a database would (`src/shelf.velt`); the answer to a request (`src/server.velt`,
`answer(request, gone)`: a page, or what comes of the basket's form, `POST /basket`, which only the shop's own pages may send); the stylesheet by hand
(`assets/shop.css`) and what serves it (`src/files.velt`); a `main` that listens with Velt's own server, a dependency by git at the compiler's commit.

`tests/pages.test.velt` asks `answer` as a listener would. `tools/way.mjs` goes the way through it in Chromium with scripts off (`velt build -o
<program>` in `apps/shop`, then `node tools/way.mjs <program>`): come in, search, a book, two into the basket, one more, one fewer.

## Found so far

Each is a place where the shop had to know how something works inside, with the line one would have liked to write. None has a way round in the shop
that hides it: the line that stands there has a comment with the date.

| What | Whose | The line one would have liked |
|---|---|---|
| Nothing listens: `pageResponse` gives an answer, and no package of the framework takes requests | the framework as a whole | `serve({ port: 8080 }, answer)` from a package of Velvet's, or a line in `docs/start.md` that names Velt's server (it works: `package.velt` here) |
| A form's `action` is an address of the app, which only a `Link` can write | L15 | `<form action={r.href(home.to())}>`; today `r.moves.history.href(home.to().href)` |
| A page that says `r.missing()` keeps the title of its route: `/books/none` is a 404 called "A book" | L15 | the title of `missing`, or none |
| The books as one constant of the module would put all requests under one lock; nothing says so where one writes it | L3, L12 | `const BOOKS: Book[] = […]`, and the compiler or a lint that says what it costs |
| Whoever asked has gone: `answer` needs a signal for `ServerOut`, and Velt's server hands its handler a request alone | the framework as a whole | `new ServerOut(request)` that takes the request's own signal |
| A stylesheet beside the app: nothing serves a file, so the shop reads its one at the start and answers for its path itself (`src/files.velt`), told by `SHOP_FILES` where the folder is | the framework as a whole | `files("assets")` beside `answer`, with types, caching and a name that changes with the content; or a word in `docs/start.md` |
| The basket from a cookie is read in `answer`, outside of any component, since a store can't wait for data | L1 | a store whose maker may be `async`, or `useData` in a store |
| `sleep(2)` wants an `i64`: a field written as `number` is refused two lines further on | Velt | a `number` that is whole taken where an `i64` is asked |
| A request that is no page (`POST /basket`) makes a `ServerOut` for its stores and has to end it by hand, in a `finally`; forgotten, the request leaves something | L3 | `await withRequest(request, (out) => …)`, which ends it on every way out |
| What comes late (`useData(…, { late: true })`) is put in its place by a few lines of script that the server sends with it: with scripts off the reader sees "…" for good, though the answer has it all | L3 | nothing to write: a way that needs no script, or a word in the docs that `late` asks for one |
| A store's maker is one for every target: the books' default would have been the server's shelf, and a page would have got the database with it. So the store throws by default and the server provides its shelf | L1 | `defineInjectable<Catalogue>("catalogue")` without a maker: it has to be provided, and asking without is an error that says where |
| Which page an address has (`pages(...)`, `App`) is for both, and its natural place was beside `answer`: nothing says that a file with `velvet/web/ssr` in it can't go to a page until the build refuses it | L6 | the build's word, early: `velt check` for the page's half too |
| `found.match({ ready })` without `pending` shows nothing while it waits, and that is right on a server; on a page the list flickers away at each key of a search | L1, L4 | to be tried in step 2: the data of the key before, shown until the next is there |

## What to do

1. (Done.) **The server's pages** with `velvet/web/ssr`: list, one book, basket. Data in memory, behind an interface that waits a little, so that something is late.
2. **The page** with `velvet/web`: takeover, filter while typing, the basket in the header.
3. **`velvet/router`** as soon as its types are frozen: a layout that stays, back and forward, an address that nobody has (404 from the server too).
4. **The order:** a form with every kind of field, wrong things said beside them, sent once. It works without a script as well, as an ordinary form.
5. **`velvet/rpc`** for likes and the order, when it is there; until then `fetch` by hand.
6. **A test in Chromium** of the way through: come in, search, put two into the basket (there, without a script: `tools/way.mjs`), order. `scripts/web/browser.mjs` drives a browser without any package.

**Common apps:** none turns green by this one. Whatever the shop finds becomes a step in one of them, or a new one: that is what it is for.

**Budget:** the list's page `page script KB` plus 3 KB for the shop; a hello page takes in none of the engine's packages (`scripts/budgets.sh hello`).

## Traps

- Plain `.css`. A CSS tool such as Tailwind is tried in another example, so that not both do it.
- No way round a gap of the framework in the shop: tell the lane whose it is, and leave a comment with the date.
- Prices in the smallest coin.
- What a reader may see is decided on the server, not by what the page hides.
- An app imports no file by a path out of its folder (`docs/layers.md`, rule 5).
