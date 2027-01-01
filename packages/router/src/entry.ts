// router (internal): the lines of a table: a page, a layout around some, an address that was. What `page`, `layout` and `moved` give has one of these, with
// the types that they have checked; here what is shown and its options are any, since a table holds those of all routes.

import type { AnyRoute } from "./route";

export abstract class Line {
  abstract get route(): AnyRoute | null;
}

export class PageLine extends Line {
  readonly own: AnyRoute;
  readonly show: any;
  readonly options: any;

  constructor(route: AnyRoute, show: any, options: any) {
    super();
    this.own = route;
    this.show = show;
    this.options = options;
  }
  get route(): AnyRoute | null {
    return this.own;
  }
}

export class LayoutLine extends Line {
  readonly own: AnyRoute | null;
  readonly show: any;
  readonly inside: readonly Line[];
  readonly options: any;

  /** `route` null: around its pages, whatever their addresses. */
  constructor(route: AnyRoute | null, show: any, inside: readonly Line[], options: any) {
    super();
    this.own = route;
    this.show = show;
    this.inside = inside;
    this.options = options;
  }
  get route(): AnyRoute | null {
    return this.own;
  }
}

export class MovedLine extends Line {
  readonly own: AnyRoute;
  /** The address it is now, for what the old one said. */
  readonly to: (params: Record<string, string>, search: string) => string;

  constructor(route: AnyRoute, to: (params: Record<string, string>, search: string) => string) {
    super();
    this.own = route;
    this.to = to;
  }
  get route(): AnyRoute | null {
    return this.own;
  }
}
