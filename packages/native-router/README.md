# velvet/native/router

Links and pages by their address, for a window of `velvet/native`. The table of pages is `velvet/router`'s. No address is seen: the pages one came by are
kept, and "back" leads back.

**Runs on:** macOS (Apple chips), Windows 11 (x64) and Linux (x64); in a browser with `velvet/wasm`, which is new ([which browsers were tried](https://github.com/velt-lang/velvet/blob/main/docs/framework/browsers.md)).

```sh
velt add velvet/native
velt add velvet/router
velt add velvet/native/router
```

In `package.velt`: `jsx: { importSource: "velvet/native" }`, and `allowNative: ["velvet/gpu", "velvet/platform", "velvet/text"]`, as Velt asks before
it uses a package's C.

```tsx
import { component, run } from "velvet/native";
import { Link, RouterProvider } from "velvet/native/router";
import { page, pages, route } from "velvet/router";

const home = route("/");
const about = route("/about");

const Home = component(() => () => <Link to={about.to()}><text>About</text></Link>);
const About = component(() => () => <Link to={home.to()}><text>Home</text></Link>);
const all = pages([page(home, Home), page(about, About)]);

async function main() {
  await run({ title: "pages", width: 320.0, height: 200.0 }, () => <RouterProvider pages={all} />);
}
```
