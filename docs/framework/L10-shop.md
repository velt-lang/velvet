# L10: the web shop

**Goal.** An app as somebody who uses the framework would write it, large enough to find what is missing: pages by address, a list with a filter, one thing with its reviews
that come late, a basket shared by all, an order with a form, an account.

**Folder:** `apps/shop`. **Uses** the framework's packages alone, so that a small clone has all it needs. **Check:** `scripts/dev.sh test shop`.

## What is there

**For a page and a server both** (no import of Velt's own modules, none of a server's: `tests/shared.test.velt` holds that until the page's script is
built from these files): the addresses (`src/routes.velt`); what a book is and the interface behind which the books are (`src/catalogue.velt`: nobody
has them by default, who has them is said where the app starts); the basket, a store, and what a browser keeps of it (`src/basket.velt`: ids and counts
in a cookie; names and prices are the shop's to say); the pages (`src/pages.velt`: the list with its search, one book with reviews that come late, the
basket with its form, 404); which address has which page (`src/site.velt`); the order: what its form has, the line to the server
that takes it, and the rules that speak while one types and count on the server (`src/order.velt`); `src/money.velt`.

**A server's alone:** the books in memory, which wait as a database would (`src/shelf.velt`); the answer to an order (`src/orders.velt`, `handleForm` of
`velvet/rpc`: what is ordered is the basket that came with the request, never a sum that the form could say); the answer to a request (`src/server.velt`,
`answer(request, gone)`: a page, or what comes of the basket's form, `POST /basket`, which only the shop's own pages may send); the stylesheet by hand
(`assets/shop.css`) and what serves it (`src/files.velt`, for GET and HEAD alone); what the listener is given (`src/handle.velt`: a file's, or a
page's and the form's); a `main` that listens with Velt's own server, a dependency by git at the compiler's commit.

`tests/pages.test.velt` asks `answer` as a listener would. `tools/way.mjs` goes the way through it in Chromium with scripts off (in `apps/shop`: `velt build -o ./shop-server`, then `node tools/way.mjs ./shop-server`): come in, the stylesheet at work, search, a book, two into the basket, one more, one fewer, an order that is wrong and then right, and a narrow screen.

## Found so far

Each is a place where the shop had to know how something works inside, or where it went wrong and nothing said so, with the line one would have liked
to write. None has a way round in the shop that hides it: the line that stands there has a comment with the date. **Unseen** marks those that the
framework lets an app's author get wrong without a word: the shop did, and a reader found them.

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
| **Unseen.** A load that failed has no value, as one that found nothing: `found.value ?? null` followed by `r.missing()` told readers, with 404, that a book doesn't exist when the shop couldn't reach its books. Now the page throws `found.error` first and the table gives it a `failed` | L1 | a `value` that can't be read past an error: `found.match` alone, with an `error` arm that must be written, or a `value` that throws what failed |
| **Unseen.** A page that shows its `failed` answers with 200: a search engine keeps "can't reach its books" as the book's page. A component for a page and a server both can't set a status | L3, L15 | the server's status for an error by itself, or `failed: (error, retry, answer) => …` with `answer.status` |
| **Unseen.** What failed is sent to the page's script by its message (`__ui.failed[…]="no connection to the books"`), though the shop's `failed` shows none of it: a message with an address or a name of the shop's inside would go to every reader | L3 | nothing sent that no render showed; or the message only where a development build asks |
| **Unseen.** `new ServerOut(request, new AbortController().signal)` compiles and runs: nothing hears that a reader has gone, and a comment beside it claimed otherwise | L3 | a `ServerOut` that takes the request's own signal, so that there is none to make up |
| **Unseen.** A form's body is read whole with `request.text()`, and nothing where one writes the handler says what bounds it. Velt's server does, with `maxBodySize`, 8 MiB unless one says less: for a form of twenty bytes that is the default nobody chose. The shop asks `content-length` first (256 bytes at most, and it must be said) and gives the listener 4096 | the framework as a whole | `await form(request, { most: 256 })`, which bounds, reads and gives the fields; and a word in `docs/start.md` on `maxBodySize` |
| A handler beside the pages has no router: where the form is sent and where its answer leads are compared and written as plain texts (`inBasket.to().href`), right at the root only, and `/basket/` is no form while it is a page | L15 | `router.of(request)` outside of a page's answer: `r.isAt(inBasket)`, `r.href(inBasket.to())` |
| A function given by its name is refused where a property has the name of some method of the program: `check: orderRules` must be `check: (input, issues) => orderRules(input, issues)`, and the error names a line of `velvet/rpc`, not the shop's | Velt (#8408) | `check: orderRules` |
| A handler of `handleForm` can't ask for a store that a page is given (`out.provide(catalogue, …)`): it has a request of its own. The order's handler makes the shelf itself | L16 | one place that says what a request has, for pages and for functions: `createServerApp({ provide: (request) => … })` |
| Where does a server keep what outlasts a request (the orders)? A store is a request's, and a constant of the module holds every request up. The shop names an order and keeps nothing | the framework as a whole | `defineInjectable.app(…)`, or a word in `docs/start.md` on the database's place |
| `found.match({ ready })` without `pending` shows nothing while it waits, and that is right on a server; on a page the list flickers away at each key of a search | L1, L4 | to be tried in step 2: the data of the key before, shown until the next is there |
| **Unseen.** `createServerApp` without `known` compiles and serves: every name that leads to the server counts as the app's own. One line in the log says so at the start, and nothing where the call is written. The shop had none until a reader said it; now `SHOP_AT` says it, and the basket's form asks the same address | L16 | `known` without a `?`, with `known: "any"` as the written-out choice for a machine of one's own |
| **Unseen.** Nothing says that a cookie an app sets is to be `Secure` where the app is reached by https: `setCookie` takes what it is given, and the session's own cookie knows it while an app's doesn't. The shop now asks its own address (`src/where.velt`) | L16 | `response.keep(name, value)` of a function's answer, which knows `known` and sets `Secure`, `HttpOnly` and `SameSite` by itself |
| **Unseen.** A text of a form has no most unless the rules say one: what is of the type `string` is taken up to the whole form's size (100 KB), and a type can't say a length | L17, L16 | `text(100)` as a field's type, which the page's `maxlength` and the server's rule both read |
| An app's server that is an object (`new Shop(known)`, made in `main` and given to the handler) doesn't build: the listener runs its handler on other threads, and the error names a closure in a page's JSX (`<JSX props 188>`), not the place that made the object. So the shop is a constant of a module (`src/here.velt`), and reads its surroundings there | Velt, the framework as a whole | a word in `docs/start.md`: the app's server is made once, as a module's constant; and an error that names the object |

## What to do

1. (Done.) **The server's pages** with `velvet/web/ssr`: list, one book, basket. Data in memory, behind an interface that waits a little, so that something is late.
2. **The page** with `velvet/web`: takeover, filter while typing, the basket in the header.
3. **`velvet/router`** as soon as its types are frozen: a layout that stays, back and forward, an address that nobody has (404 from the server too).
4. (Done on a server; the script's half comes with step 2.) **The order:** a form with every kind of field, wrong things said beside them, sent once. It works without a script as well, as an ordinary form.
5. (The order: done.) **`velvet/rpc`** for likes and the order, when it is there; until then `fetch` by hand.
6. **A test in Chromium** of the way through: come in, search, put two into the basket (there, without a script: `tools/way.mjs`), order. `scripts/web/browser.mjs` drives a browser without any package.

**Common apps:** none turns green by this one. Whatever the shop finds becomes a step in one of them, or a new one: that is what it is for.

**Budget:** the list's page `page script KB` plus 3 KB for the shop; a hello page takes in none of the engine's packages (`scripts/budgets.sh hello`).

## Traps

- Plain `.css`. A CSS tool such as Tailwind is tried in another example, so that not both do it.
- No way round a gap of the framework in the shop: tell the lane whose it is, and leave a comment with the date.
- Prices in the smallest coin.
- What a reader may see is decided on the server, not by what the page hides.
- An app imports no file by a path out of its folder (`docs/layers.md`, rule 5).
