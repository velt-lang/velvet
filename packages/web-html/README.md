# velvet/web/html

HTML's tags, attributes and events as types, and the `Html` that a page and a server both write to. **An app doesn't name this package:** it comes along with
`velvet/web` and `velvet/web/ssr`, which give what an app needs of it.

**Runs on:** wherever the server's half of those two does, tested on macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/web/html
```

```ts
// src/safe.velt
import { trustedHtml, type TrustedHtml } from "velvet/web/html";

/** Markup that the app made itself: everything else is escaped. */
export const mark: TrustedHtml = trustedHtml("<b>new</b>");
```
