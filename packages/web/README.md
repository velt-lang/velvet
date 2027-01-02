# velvet/web

Components for a web page and for the server that writes it: one file for both. The server answers with HTML, and the page's script takes that over
without making an element anew.

**Runs on:** a server's half where Velt does, tested on macOS (Apple chips), Windows 11 (x64) and Linux (x64). **The page's half isn't in the package yet:** its script is
made from a checkout of Velvet's repository alone so far, and is tested there in Chromium.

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

`velvet/web/ssr` writes it on a server. `hydrate` and `mount` of `velvet/web/page` are how a page's script begins, once one can be made from the package.
[The first hour](https://github.com/velt-lang/velvet/blob/main/docs/start.md) goes from here to a whole app.
