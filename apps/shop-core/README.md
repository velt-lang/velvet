# shop/core

The shop without its pages: what the shop in a browser (`apps/shop`) and the shop in a window (`apps/shop-window`) share. Both name it in
their `package.velt`, as anybody would who builds one app for a page and for a window.

| File | What it is |
|---|---|
| `src/routes.velt` | the shop's addresses: one file for every target, so a link can't lead where no page is |
| `src/catalogue.velt` | what a book is, and the interface behind which the books are |
| `src/shelf.velt` | the books, in memory, behind that interface: a server's own, and a window's, which has no server to ask |
| `src/money.velt` | a sum as a reader sees it |
| `src/basket.velt` | the basket, a store, and how it is kept as a text |

It imports `velvet/core` and `velvet/router` and nothing of a target: no tag is written here. Its tests are the two apps': each walks
through these files, and each app's `mutations.txt` has the breaks its own tests notice.

```ts
import { basket } from "shop/core/basket";
import { book, home } from "shop/core/routes";
```
