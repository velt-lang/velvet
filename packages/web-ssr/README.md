# velvet/web/ssr

Components as HTML, written on a server for one request each, whole or in parts while it waits for data.

**Runs on:** wherever Velt does: it has no code of a system. Tested on macOS (Apple chips), Windows 11 (x64) and Linux (x64).

```sh
velt add velvet/web/ssr
```

In `package.velt`: `jsx: { importSource: "velvet/web/ssr" }`.

```tsx
import { component, pageText, ServerOut } from "velvet/web/ssr";

const Hello = component<{ name: string }>(({ props }) => () => <p>Hello {props.name}</p>);

async function main() {
  const out = new ServerOut(new Request("http://localhost/"), new AbortController().signal);
  console.log(await pageText((to) => Hello({ name: "<Ann>" }, to), out));
}
```

```text
<p>Hello &lt;Ann&gt;</p>
```

`pageResponse` makes the whole answer of it. A component that a page shows too is written with `velvet/web`.
