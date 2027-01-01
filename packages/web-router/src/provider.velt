// web/router: `RouterProvider` for a table that a page and a server share. In a page it is packages/web/browser/routing.ts.

import { createRouter, router, RouterView } from "velvet/router";
import type { RouterProviderProps } from "velvet/router";
import { baseOf } from "velvet/router/base";
import { component, Html } from "velvet/web";
import { historyOf } from "#history";

/** `base`: what the app lies under, "/shop". */
export type ProviderProps = RouterProviderProps<Html> & { base?: string };

/**
 * Around the app, in the file that a page and a server share: `<RouterProvider pages={pages} />`.
 *
 * In a page, after a change: `document.title`, which is read out; the focus goes to the new page's beginning, or to what has `autofocus` there; it is scrolled to the
 * top or to the `#id`. After back and forward it is scrolled to where it was, once the page has its data. When only the query is another one the focus stays and
 * nothing is read out.
 *
 * On a server the address is the request's. `beforeEnter` is waited for before anything is written; then the status: 200, 404 where no page has the address or one said
 * `missing()`, 303 for `redirect()` and a guard's place, 308 for `moved`. The page's title is the answer's.
 */
export const RouterProvider = component<ProviderProps>(({ props, slots, out, provide }) => {
  const here = out as Html;
  const history = historyOf(here, baseOf(props.base));
  provide(router, createRouter<Html>(here, { pages: props.pages, history }));
  return () => slots.default?.() ?? <RouterView />;
});
