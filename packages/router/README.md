# velvet/router

Pages by their address, in layouts that stay standing when one goes from page to page. An address is a `route`, and its parameters are checked when a
link is written. `Link` and `RouterProvider` are each target's own: `velvet/native/router` for a window, `velvet/web/router` for a page and a server.

**Runs on:** wherever Velt does: it has no code of a system. Tested on macOS (Apple chips), Windows 11 (x64) and Linux (x64); in a page's script only from a checkout of Velvet's repository so far, tested in Chromium.

```sh
velt add velvet/router
```

```ts
import { route } from "velvet/router";

const home = route("/");
const book = route("/books/:id");

function main() {
  console.log(home.to().href);
  console.log(book.to({ id: "42" }).href);
}
```

```text
/
/books/42
```

`pages`, `page` and `layout` put components under such routes:
[The first hour, part 3](https://github.com/velt-lang/velvet/blob/main/docs/start.md#3-pages-by-their-address).
