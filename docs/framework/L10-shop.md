# L10: the web shop

**Goal.** An app as somebody who uses the framework would write it, large enough to find what is missing: pages by address, a list with a filter, one thing with its reviews
that come late, a basket shared by all, an order with a form, an account.

**Folder:** `apps/shop`. **Uses** the framework's packages alone, so that a small clone has all it needs. **Check:** `scripts/dev.sh test shop`.

## What is there

The basket (`src/basket.velt`), a store with its tests, and a `main` that says what is in one.

## What to do

1. **The server's pages** with `velvet/web/ssr`: list, one book, basket. Data in memory, behind an interface that waits a little, so that something is late.
2. **The page** with `velvet/web`: takeover, filter while typing, the basket in the header.
3. **`velvet/router`** as soon as its types are frozen: a layout that stays, back and forward, an address that nobody has (404 from the server too).
4. **The order:** a form with every kind of field, wrong things said beside them, sent once. It works without a script as well, as an ordinary form.
5. **`velvet/rpc`** for likes and the order, when it is there; until then `fetch` by hand.
6. **A test in Chromium** of the way through: come in, search, put two into the basket, order. `scripts/web/browser.mjs` drives a browser without any package.

**Common apps:** none turns green by this one. Whatever the shop finds becomes a step in one of them, or a new one: that is what it is for.

**Budget:** the list's page `page script KB` plus 3 KB for the shop; a hello page takes in none of the engine's packages (`scripts/budgets.sh hello`).

## Traps

- Plain `.css`. A CSS tool such as Tailwind is tried in another example, so that not both do it.
- No way round a gap of the framework in the shop: tell the lane whose it is, and leave a comment with the date.
- Prices in the smallest coin.
- What a reader may see is decided on the server, not by what the page hides.
- An app imports no file by a path out of its folder (`docs/layers.md`, rule 5).
