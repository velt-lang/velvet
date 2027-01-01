// common: the app of routed.tsx without a router, for the size of its script (page.mjs): the same layout, pages and load. What the other weighs more is the
// router's.

import { component } from "velvet";
import type { Define } from "velvet";

const Shell = component<Define.Slot<"default">>(({ slots }) => () => (
  <main><a href="/">Home</a><a href="/books/7">Seven</a>{slots.default?.()}</main>
));
const Home = component(() => () => <h1>Home</h1>);
const Book = component<{ id: string; page: number }>(({ props, useData }) => {
  const found = useData(() => `book-${props.id}`, async () => "Kindred");
  return () => <h1>{found.value ?? "…"} {props.page}</h1>;
});

export const App = component(() => () => <Shell>{location.pathname === "/" ? <Home /> : <Book id="7" page={1} />}</Shell>);
