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
export type Comes = "beside" | "over" | "at once";
export type PageOptions<A, Q> = {
  title?: string | ((at: At<A, Q>) => string);
  comes?: Comes;
  beforeEnter?: Guard<At<A, Q>>;
  failed?: Failed;
};
declare const LINE: unique symbol;
/** A line of the table: how it is kept is the router's own, so an app sees none of it. (It is a `Line`.) */
export type Entry = { readonly [LINE]: true };
export function page<A, Q>(route: Route<A, Q>, show: Shows<{}> | Shows<At<A, Q>>, options?: PageOptions<A, Q>): Entry {
  return new Line(route, show, options) as unknown as Entry;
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
  return (first instanceof AnyRoute ? new Line(first, second, fourth, third) : new Line(null, first, third, second)) as unknown as Entry;
}
export function moved<A, Q>(from: Route<A, Q>, to: (at: At<A, Q>) => Place): Entry {
  return new Line(from, null, undefined, null, (params, search) => to(from.said(params, search)).href) as unknown as Entry;
}
export type PagesOptions = { missing?: Shows<{}>; failed?: Failed };
/** What an app's table is, for who shows its pages (`tableOf`). */
export class Tabled {
  readonly options: PagesOptions;
  readonly table: Table;

  constructor(entries: readonly Entry[], options: PagesOptions) {
    this.table = new Table(entries as unknown as readonly Line[]);
    this.options = options;
  }
}
declare const TABLE: unique symbol;
/** An app's table: how it is kept is the router's own here too. (It is a `Tabled`.) */
export type Pages = { readonly [TABLE]: true };
export function pages(entries: readonly Entry[], options?: PagesOptions): Pages {
  return new Tabled(entries, options ?? {}) as unknown as Pages;
}
/** (Not in the package's index.) */
export const tableOf = (pages: Pages) => pages as unknown as Tabled;
