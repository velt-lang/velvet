# velvet/web/router

Links and pages by their address, for a page of a browser and for the server that writes it. The table of pages is `velvet/router`'s.

**Runs on:** a server's half where Velt does, tested on macOS (Apple chips), Windows 11 (x64) and Linux (x64). **The page's half isn't in the package yet:** its script is
made from a checkout of Velvet's repository alone so far, and is tested there in Chromium.

```sh
velt add velvet/web
velt add velvet/router
velt add velvet/web/router
```

In `package.velt`: `jsx: { importSource: "velvet/web" }`.

```tsx
// src/app.velt
import { page, pages, route } from "velvet/router";
import { component } from "velvet/web";
import { Link, RouterProvider } from "velvet/web/router";

const home = route("/");
const about = route("/about");

const Home = component<{}>(() => () => <Link to={about.to()}>About</Link>);
const About = component<{}>(() => () => <Link to={home.to()}>Home</Link>);
const all = pages([page(home, Home, { title: "Home" }), page(about, About, { title: "About" })]);

export const App = component<{}>(() => () => <RouterProvider pages={all} />);
```
