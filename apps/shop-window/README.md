# shop-window

The shop's books and basket in a window: an app for a window written as the shop is, with the list of `velvet/headless`.

```sh
source scripts/env.sh        # in Velvet's checkout: the compiler
cd apps/shop-window
velt install
velt run                     # the window
velt test                    # on a stage that is never shown
velt run tools/picture.velt  # a still of it, where no window can be shown: shop-window.png
```

## Keys

The list of books has the focus when the window opens.

| Key | What it does |
|---|---|
| Down, Up | to the next or the previous book; the ends stop |
| Home, End | to the first or the last book |
| Enter, Space | chooses the book the keys are on; on a button, presses it |
| Tab | from the list to "Put in the basket", then to each "Take one" of the basket; Shift and Tab go back |

Moving chooses nothing: the row the keys are on is raised, the chosen one has the shop's colour. "Put in the basket" can be pressed once a book is
chosen. A press on a row chooses it too.

## What is whose

- `src/shop.velt`: the window's own: its tags, styles, the names of its keys.
- `src/basket.velt`: the shop's basket, a copy of `apps/shop/src/basket.velt`: a store of `velvet/core`, which needed no change for a window. It is the
  app's, so every window of it shows the same basket.
- `src/books.velt`: the books on offer.
- The list's state and what the keys do are `Choice`'s, of `velvet/headless`: the same component stands in the shop's HTML.
