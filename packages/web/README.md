# velvet/web

Components for a web page and for the server that writes it: one file for both. The server answers with HTML, and the page's script takes that over
without making an element anew.

**Runs on:** a server's half where Velt does, tested on macOS (Apple chips), Windows 11 (x64) and Linux (x64); the page's half in browsers, tested in
Chromium, Firefox and WebKitGTK ([which, and what is missing where](https://github.com/velt-lang/velvet/blob/main/docs/framework/browsers.md)).

```sh
velt add velvet/web
```

In `package.velt`: `jsx: { importSource: "velvet/web" }`.

```tsx
// src/count.velt
import { component } from "velvet/web";

export const Count = component<{}>(({ signal }) => {
  const pressed = signal(0);
  return () => (
    <button onClick={() => { pressed.value += 1; }}>
      Pressed {pressed.value} times
    </button>
  );
});
```

`velvet/web/ssr` writes it on a server, into an element of the page, here the one with the id `app`. The page's script begins with a file of its own, which takes it over
from there; `mount` in place of `hydrate` fills an element that is empty:

```tsx
// src/page.velt
import { hydrate } from "velvet/web/page";
import { Count } from "./count";

const root = document.getElementById("app");
if (root !== null) {
  hydrate(Count, root);
}
```

`velt build --js src/page.velt` makes that script, as modules for a browser.
[The first hour](https://github.com/velt-lang/velvet/blob/main/docs/start.md) goes from here to a whole app.
