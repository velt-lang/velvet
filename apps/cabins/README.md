# Stillwater

A site to find and book a cabin in the forest: a front page, a list with filters, a page for each cabin, booking in two steps, trips, signing in. Every
page comes from the server whole, and is alive from then on: no document is loaded anew but at signing in and out. It is the example of a full app
with `velvet/web`, written as somebody who uses the framework would write it. The lakes, the cabins and their guests are made up; the pictures were
made by `velvet/3d`.

```
velt install
velt test
velt run src/server/main.velt
```

then `http://localhost:3000`. What the program reads from its surroundings stands at the top of `src/server/main.velt`; what it keeps, and that it is
gone after a restart, in [`src/server/README.md`](src/server/README.md).

The page's script is a file beside the stylesheet, `cabins.js`, in the folder that `CABINS_FILES` names. The compiler that this repository is pinned to
builds none for a browser yet; in the repository `scripts/web/cabins-script.mjs <folder>` fills a folder with all three. Without it every page works all
the same: links, the search, hearts and booking are the browser's own then.

## Where what is

- `src/lines.ts`: what the server can be asked, with the types of both directions. The pages and the server both have this file.
- `src/routes.ts`: the addresses. What somebody chooses, a filter, the days, stands in the address, so a link shows the same and back leads to it.
- `src/table.tsx`: which page has which address, and the whole app.
- `src/pages/`: the pages and their parts, a file each. `src/written/`: the cabins in words.
- `src/server/`: the answers, what is kept, and the page around a page.
- `page/`: where the script begins, and the few things that only a browser does (`acts.ts`): light and dark, scrolling, the picture that grows.
- `public/`: the stylesheet, an ordinary one, and the pictures in three widths.

## What may be worth copying

- **One function for the page and the server.** The filters (`narrowed.ts`), what a stay costs (`price.ts`) and what is against one (`fits.ts`) are plain
  functions. The page asks them while somebody drags or types, the server asks them again or writes the page with them. So a slider asks nobody, and
  the same address without a script gives the same list.
- **A heart answers at once** (`pages/heart.tsx`): it shows what was pressed, asks afterwards, and goes back when the server says no. Pressed twice
  quickly, the last press counts.
- **Fetched when somebody comes near** (`ahead.ts`): a finger or a pointer at a card begins to ask for that cabin.
- **A calendar where the script is, the browser's own fields where it isn't**: both are in the page, and `@media (scripting: none)` says which is seen.
- **Light or dark** is the system's until somebody presses the button; then a cookie says it, and the server writes the next page so, which never comes in
  the other one first.
- **An address is what anybody wrote.** `daysOf` takes two days out of one and gives none for what is no day.

## Checks

`velt test` here; in the repository also `scripts/web/cabins-walk.sh`, which builds the program and walks through it in a browser, without a script and with it.
