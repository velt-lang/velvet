// velvet/router in a page: `page`, `layout`, `moved` and `pages`, as src/pages.velt has them, where they are explained. A page has one target, so
// no `Out` is in these types: that is why they are written twice, and nothing else of the table is.

import type { Child, Define, Part, Tag } from "velvet/core";
import { Line } from "../src/entry";
import type { Guard } from "../src/guard";
import { AnyRoute } from "../src/route";
import type { At, Place, Route } from "../src/route";
import { Table } from "../src/table";

export type Shows<P> = (props: P) => Part;
export type Failed = (error: Error, retry: () => void) => Child;
export type PageOptions<A, Q> = {
  title?: string | ((at: At<A, Q>) => string);
  beforeEnter?: Guard<At<A, Q>>;
  failed?: Failed;
};
/** A line of the table. (In src/pages.velt it has one: there its type also says the target.) */
export { Line as Entry };
type Entry = Line;
export function page<A, Q>(route: Route<A, Q>, show: Shows<{}> | Shows<At<A, Q>>, options?: PageOptions<A, Q>): Entry {
  return new Line(route, show, options);
}
export type LayoutProps<R = null> = Define.Slot<"default"> & (R extends Route<infer A, infer _> ? { readonly params: A } : {});
export type LayoutOptions = { failed?: Failed; missing?: () => Child };
export function layout(show: Shows<Tag<LayoutProps>>, inside: readonly Entry[], options?: LayoutOptions): Entry;
export function layout<A, Q>(
  route: Route<A, Q>,
  show: Shows<Tag<Define.Slot<"default"> & { readonly params: A }>>,
  inside: readonly Entry[],
  options?: LayoutOptions,
): Entry;
export function layout(first: any, second: any, third?: any, fourth?: any): Entry {
  return first instanceof AnyRoute ? new Line(first, second, fourth, third) : new Line(null, first, third, second);
}
export function moved<A, Q>(from: Route<A, Q>, to: (at: At<A, Q>) => Place): Entry {
  return new Line(from, null, null, null, (params, search) => to(from.said(params, search)).href);
}
export type PagesOptions = { missing?: Shows<{}>; failed?: Failed };
export class Pages {
  readonly options: PagesOptions;
  /** (This package only.) */
  readonly table: Table;

  constructor(entries: readonly Entry[], options: PagesOptions) {
    this.table = new Table(entries);
    this.options = options;
  }
}
export function pages(entries: readonly Entry[], options?: PagesOptions): Pages {
  return new Pages(entries, options ?? {});
}
/** (For tests: as src/pages.velt has it, where an app's table says less than it holds.) */
export const tableOf = (pages: Pages): Pages => pages;
