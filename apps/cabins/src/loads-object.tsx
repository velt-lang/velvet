// cabins (a trial, not to be merged): a route that many tasks read, in a program with one page that loads an object.

import { serve } from "velt/net/http/server";
import { page, pages, route } from "velvet/router";
import { component } from "velvet/web";
import { RouterProvider } from "velvet/web/router";
import { pageResponse, ServerOut } from "velvet/web/ssr";

type One = { slug: string };

const home = route("/");

const Page = component<{}>(({ useData }) => {
  const found = useData("x", async (): Promise<One> => ({ slug: "a" }));
  return () => <p>{found.value?.slug ?? ""}</p>;
});
const ALL = pages([page(home, Page)]);
const App = component<{}>(() => () => <RouterProvider pages={ALL} />);

/** Turns, with the route read once before them. */
async function work(n: i64): Promise<i64> {
  let sum: i64 = home.to().href.length as i64;
  for (let i: i64 = 0; i < n; i++) {
    sum = (sum * 31 + i) % 1000003;
  }
  return sum;
}

async function main() {
  if (Date.now() < 5) {
    await serve({ port: 3999 }, async (request) => {
      const out = new ServerOut(request, request.signal);
      return await pageResponse((to) => App({}, to), out, { html: "<title></title><!--app-->" });
    });
  }
  const t = performance.now();
  const all: Promise<i64>[] = [];
  for (let i = 0; i < 32; i++) {
    all.push(spawn(work(20000000)));
  }
  let sum: i64 = 0;
  for (const one of await Promise.all(all)) {
    sum += one;
  }
  console.log(`${sum} ${Math.round(performance.now() - t)} ms`);
}
