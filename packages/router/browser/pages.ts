// velvet/router in a page: `page`, `layout`, `moved` and `pages`, as src/pages.velt has them, where they are explained. A page has one target, so
// no `Out` is in these types: that is why they are written twice, and nothing else of the table is.

import type { Child, Define, Part, StoreContext, Tag } from "velvet/core";
import { LayoutLine, Line, MovedLine, PageLine } from "../src/entry";
import { AnyRoute, atOf } from "../src/route";
import type { At, Place, Route } from "../src/route";
import { Table } from "../src/table";

export type Shows<P> = (props: P) => Part;
export type Answer = Place | "missing" | null;
export type Guard<T> = (to: T, stores: StoreContext) => Answer | Promise<Answer>;
export type Failed = (error: Error, retry: () => void) => Child;
export type PageOptions<A, Q> = {
  title?: string | ((at: At<A, Q>) => string);
  beforeEnter?: Guard<At<A, Q>>;
  failed?: Failed;
};
/** A line of the table. */
export class Entry {
  /** (This package only.) */
  readonly line: Line;

  constructor(line: Line) {
    this.line = line;
  }
}
export function page<A, Q>(route: Route<A, Q>, show: Shows<{}> | Shows<At<A, Q>>, options?: PageOptions<A, Q>): Entry {
  return new Entry(new PageLine(route, show, options));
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
  const lines = (inside: readonly Entry[]): Line[] => inside.map((e) => e.line);
  return new Entry(
    first instanceof AnyRoute ? new LayoutLine(first, second, lines(third), fourth) : new LayoutLine(null, first, lines(second), third),
  );
}
export function moved<A, Q>(from: Route<A, Q>, to: (at: At<A, Q>) => Place): Entry {
  return new Entry(new MovedLine(from, (params, search) => to(atOf(from, params, search)).href));
}
export type PagesOptions = { missing?: Shows<{}>; failed?: Failed };
export class Pages {
  readonly entries: readonly Entry[];
  readonly options: PagesOptions;
  /** (This package only.) */
  readonly table: Table;

  constructor(entries: readonly Entry[], options: PagesOptions) {
    this.entries = entries;
    this.table = new Table(entries.map((e) => e.line));
    this.options = options;
  }
}
export function pages(entries: readonly Entry[], options?: PagesOptions): Pages {
  return new Pages(entries, options ?? {});
}

