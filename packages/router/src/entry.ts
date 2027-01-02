// router (internal): a line of a table: a page, a layout around some, an address that was. What `page`, `layout` and `moved` give has one of these, with the
// types that they have checked; here a function of the table takes any, since a table holds those of all routes.

import type { Child, StoreContext } from "velvet/core";
import type { Answer } from "./guard";
import type { AnyRoute } from "./route";

/** The address it is now, for what the old one said. */
export type To = (params: Record<string, string>, search: string) => string;

/**
 * What is shown, as the table calls it: with the props of its route, and where it writes to. `page` and `layout` make it, where the types are known that
 * the component has; what it gives is a window's element, or nothing.
 */
export type Show = (props: any, out: any) => unknown;

/** What a line says beside that: a page's `PageOptions` and a layout's `LayoutOptions`, each with what it has. */
export type Said = {
  readonly title?: string | ((at: any) => string);
  readonly beforeEnter?: (to: any, stores: StoreContext) => Answer | Promise<Answer>;
  readonly failed?: (error: Error, retry: () => void) => Child;
  readonly missing?: () => Child;
  /** `Comes`, of a page. */
  readonly comes?: "beside" | "over" | "at once";
  /** Of a layout that is a tab (`tab`). */
  readonly tab?: TabSaid;
  /** Of a layout that is a list and its pages (`list`), the list the first in it: what is shown beside it while nothing is chosen. */
  readonly list?: { readonly empty?: () => Child };
};
/** What an app says of a tab. */
export type TabSaid = {
  readonly title: string;
  /** Made anew for each place that it is shown in. `open`: one is in this tab. */
  readonly icon?: (open: boolean) => Child;
};
/** What the table says for all of them. */
export type Usual = {
  readonly missing?: Show;
  readonly failed?: (error: Error, retry: () => void) => Child;
};

export class Line {
  /** Null: a layout around its pages, whatever their addresses. */
  readonly route: AnyRoute | null;
  /** Null: of an address that was. */
  readonly show: Show | null;
  readonly options: Said | undefined;
  /** Of a layout; else null. */
  readonly inside: (readonly Line[]) | null;
  /** Of an address that was; else null. */
  readonly to: To | null;

  constructor(
    route: AnyRoute | null,
    show: Show | null,
    options: Said | undefined,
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
