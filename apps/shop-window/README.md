# shop-window

The shop in a window: the shop's own books, addresses and basket, written as an app for a window is. Its pages go by the same routes as the
shop's pages in a browser, on the window's router; its list, its question and what opens under a book are parts of `velvet/headless`.

```sh
source scripts/env.sh                    # in Velvet's checkout: the compiler
cd apps/shop-window
velt install
velt run                                 # the window
velt test                                # on a stage that is never shown
velt run tools/picture.velt              # a still of it, where no window can be shown: shop-window.png
velt run tools/picture.velt book.png book    # the page of one book; `ask`: the question before the basket is emptied
```

## Pages

| Address | What is there |
|---|---|
| `/` with `q` | the books, those with all the words of `q` in title or author; the field writes `q` as one types |
| `/books/:id` | one book: what it is, into the basket, and what readers said, which is asked for when it is opened |

No address is seen in a window. The page one came from stays as it was, unseen: back from a book, the list has its search, the chosen
book and the focus where they were. The basket stands beside every page.

## Keys

The list of books has the focus when the window opens; on a book's page, "Back" has it.

| Key | What it does |
|---|---|
| Down, Up | to the next or the previous book; the ends stop |
| Home, End | to the first or the last book |
| Enter, Space | chooses the book the keys are on; on a button, presses it |
| Tab | from the field to the list, to "Put in the basket" and "Open", then to each "Take one" of the basket; Shift and Tab go back |
| Escape | closes the question whether to empty the basket, and empties nothing |

Moving chooses nothing: the row the keys are on is raised, the chosen one has the shop's colour. "Put in the basket" and "Open" can be
pressed once a book is chosen. A press on a row chooses it too.

## What is whose

- `src/routes.velt`, `src/catalogue.velt`, `src/shelf.velt`, `src/money.velt`: the shop's, letter for letter: its addresses, what a book
  is and who has the books, the books themselves, and how a sum is written. They are copies of the files in `apps/shop/src`, as the two
  apps can't share files yet (each is a package with packages of its own); a test fails when one differs. A window has no server to ask,
  so its books are the shelf, in memory.
- `src/basket.velt`: the shop's basket as it was when this app began, a store of `velvet/core`, which needed no change for a window. It
  is the app's, so every window of it shows the same basket.
- `src/shop.velt`: the table of pages and who has the books. `src/frame.velt`: what stands around every page. `src/list.velt`,
  `src/book.velt`: the two pages. `src/emptying.velt`: the question. `src/look.velt`: styles and the button. These are the window's own:
  its tags, its styles, the names of its keys.
- The list's state and what the keys do are `Choice`'s, the question's `Dialog`'s, what opens under a book `Disclosure`'s, all of
  `velvet/headless`: the same components stand in the shop's HTML.
