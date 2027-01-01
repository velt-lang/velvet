// router (internal): a line of a table: a page, a layout around some, an address that was. What `page`, `layout` and `moved` give has one of these, with the
// types that they have checked; here the options are any, and what is shown takes any, since a table holds those of all routes.

import type { AnyRoute } from "./route";

/** The address it is now, for what the old one said. */
export type To = (params: Record<string, string>, search: string) => string;

/**
 * What is shown, as the table calls it: with the props of its route, and where it writes to. `page` and `layout` make it, where the types are known that
 * the component has; what it gives is a window's element, or nothing.
 */
export type Show = (props: any, out: any) => unknown;

export class Line {
  /** Null: a layout around its pages, whatever their addresses. */
  readonly route: AnyRoute | null;
  /** Null: of an address that was. */
  readonly show: Show | null;
  readonly options: any;
  /** Of a layout; else null. */
  readonly inside: (readonly Line[]) | null;
  /** Of an address that was; else null. */
  readonly to: To | null;

  constructor(
    route: AnyRoute | null,
    show: Show | null,
    options: any,
    inside: (readonly Line[]) | null = null,
    to: To | null = null,
  ) {
    this.route = route;
    this.show = show;
    this.options = options;
    this.inside = inside;
    this.to = to;
  }
}
