// cabins: which page has which address, and the whole of the app: the server writes it, a page's script takes it over.

import { layout, page, pages } from "velvet/router";
import { component } from "velvet/web";
import { RouterProvider } from "velvet/web/router";
import { acts } from "./acts";
import type { Acts } from "./acts";
import { Frame } from "./pages/frame";
import { Front } from "./pages/front";
import { home } from "./routes";

const ALL = pages([
  layout(Frame, [page(home, Front, { title: "Stillwater: log cabins by two lakes" })]),
]);

/** `browser`: what the page's script can do that a server can't. */
export const App = component<{ browser?: Acts }>(({ props, provide }) => {
  if (props.browser !== undefined) {
    provide(acts, props.browser);
  }
  return () => <RouterProvider pages={ALL} />;
});
