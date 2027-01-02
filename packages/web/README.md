# velvet/web

Components for a web page and for the server that writes it: one file for both. The server answers with HTML, and the page's script takes that over
without making an element anew.

**Runs on:** the page's half in browsers, tested in Chromium; the server's half where Velt does, tested on macOS (Apple chips), Windows 11 (x64) and Linux (x64).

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

`velvet/web/ssr` writes it on a server; `hydrate` and `mount` of `velvet/web/page` bring it to life in a page.
[The first hour](https://github.com/velt-lang/velvet/blob/main/docs/start.md) goes from here to a whole app.
