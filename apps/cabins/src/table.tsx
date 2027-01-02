// cabins: which page has which address, and the whole of the app: the server writes it, a page's script takes it over.

import { layout, page, pages } from "velvet/router";
import { component } from "velvet/web";
import { Link, RouterProvider } from "velvet/web/router";
import { acts } from "./acts";
import type { Acts } from "./acts";
import { All } from "./pages/all";
import { One } from "./pages/cabin";
import { Frame } from "./pages/frame";
import { Front } from "./pages/front";
import { all, booking, cabin, home, join, signIn, trip, trips } from "./routes";

const Lost = component<{}>(
  () => () => (
    <main class="none wide">
      <h1>There is only forest here</h1>
      <p>No page of ours has this address.</p>
      <Link class="more" to={all.to()}>
        Back to the cabins
      </Link>
    </main>
  ),
);

/** Where the pages for booking and signing in will be. */
const Soon = component<{}>(() => () => (
  <main class="none wide">
    <h1>This door isn't cut yet</h1>
    <p>Booking and signing in are still being built. The cabins are all there.</p>
    <Link class="more" to={all.to()}>
      Back to the cabins
    </Link>
  </main>
));

const ALL = pages(
  [
    layout(
      Frame,
      [
        page(home, Front, { title: "Stillwater: log cabins by two lakes" }),
        page(all, All, { title: "Cabins at Stillwater" }),
        page(cabin, One, { title: ({ params }) => `${titled(params.slug)} at Stillwater` }),
      page(booking, Soon, { title: "Soon at Stillwater" }),
      page(trips, Soon, { title: "Soon at Stillwater" }),
      page(trip, Soon, { title: "Soon at Stillwater" }),
      page(signIn, Soon, { title: "Soon at Stillwater" }),
      page(join, Soon, { title: "Soon at Stillwater" }),
      ],
      { missing: () => <Lost /> },
    ),
  ],
  { missing: Lost },
);

/** "heron-point": "Heron Point". */
function titled(slug: string): string {
  return slug
    .split("-")
    .map((word) => `${word.slice(0, 1).toUpperCase()}${word.slice(1)}`)
    .join(" ");
}

/** `browser`: what the page's script can do that a server can't. */
export const App = component<{ browser?: Acts }>(({ props, provide, inject }) => {
  if (props.browser !== undefined) {
    provide(acts, props.browser);
  }
  const { changes } = props.browser ?? inject(acts);
  return () => <RouterProvider pages={ALL} change={(show, move) => changes(show, move)} />;
});
