// velvet/router: `route`, the address of a page, with what is variable in it. An app's routes stand in a file without tags, which all its targets
// share; which page shows one says each target's own table (pages.velt).

import type { Chain } from "./chain";
import { askedOf, readQuery, writeQuery } from "./field";
import type { Asked, QueryOf, SomeOf } from "./field";
import { ownPath } from "velvet/core";
import { DEV } from "velvet/core/target";
import { Form } from "./path";

/**
 * The names in a path's text: "/shelves/:shelf/books/:id" has "shelf" and "id"; "/files/:path*" takes all the rest as `path`. As many as four:
 * a type can't refer to itself in Velt yet, so there is one for each. With that this becomes one type, and nobody's code changes.
 */
export type Names<P extends string> = P extends `${infer _}:${infer N}/${infer R}` ? Bare<N> | Names3<R> : Last<P>;
type Names3<P extends string> = P extends `${infer _}:${infer N}/${infer R}` ? Bare<N> | Names2<R> : Last<P>;
type Names2<P extends string> = P extends `${infer _}:${infer N}/${infer R}` ? Bare<N> | Last<R> : Last<P>;
type Last<P extends string> = P extends `${infer _}:${infer N}/${infer _}` ? Bare<N> : P extends `${infer _}:${infer N}` ? Bare<N> : never;
type Bare<N extends string> = N extends `${infer M}*` ? M : N;

/**
 * What a path's text asks for: `{ id: string }`. Always texts, decoded: so one may hold a "/", which stood in the address as %2F. An address that can't be decoded, "/books/%zz", or
 * that has a %00 is one that nobody has: `missing` and 404, never an error of the page.
 */
export type Params<P extends string> = { readonly [K in Names<P>]: string };

/**
 * Where a link leads: a route with all that it needs. Only from a route comes one (`to`), so there is none that leads nowhere, or out of the app: its
 * `href` begins with one "/", and what a param or a query says is encoded.
 */
export class Place {
  /** As it stands in the address, without what the app lies under (`base`): "/books/7?page=2#notes". */
  readonly href: string;
  /** Its path alone, encoded: kept, as each link asks to know whether one is there. (And nothing that only looks like a place is one, for tsc too.) */
  readonly #path: string;

  /** `path`: given by who has it at hand, which is every link. */
  private constructor(href: string, path: string = href.split("#")[0].split("?")[0]) {
    this.href = href;
    this.#path = path;
  }
  /**
   * What `to` calls (this package only). `search`: its query as it stands in the address, without a "?". It throws where another address, or none, would
   * come of a param: for an empty one, "." and "..", one for `:rest*` that has a "/" at its begin or end, a backslash or a control character.
   */
  static of<A>(form: Form, params: A, search: string): Place {
    const path = form.write(params);
    return new Place(search === "" ? path : `${path}?${search}`, path);
  }
  /** Where one is when nobody has the address (this package only). "": it isn't one of this app, so no link leads there. */
  static lost(address: string): Place {
    return new Place(ownPath(address) ?? "");
  }
  /** What `Router.isAt` says (this package only). */
  isAt(place: Place, within: boolean): boolean {
    const there = place.#path;
    return this.#path === there ||
      within && this.#path.startsWith(there === "/" ? "/" : `${there}/`);
  }
  /** The same place, at the element with this id: `book.to({ id }).at("notes")`. */
  at(id: string): Place {
    const [before] = this.href.split("#");
    return new Place(id === "" ? before : `${before}#${encodeURIComponent(id)}`);
  }
}

/** A route, whatever its params and its query. */
export abstract class AnyRoute {
  /** (This package only.) */
  readonly form: Form;

  /** Throws for a path that `route` may not have. */
  constructor(path: string) {
    this.form = new Form(path);
  }
  get path(): string {
    return this.form.path;
  }
  /** The place that an address of this route says (this package only). */
  abstract place(params: Record<string, string>, search: string): Place;
  /** What its page is given there (this package only). */
  abstract said(params: Record<string, string>, search: string): any;
}

/** `A`: its params, `Q`: the fields of its query. What `route` gives has `to` beside it. */
export abstract class Route<A, Q> extends AnyRoute {
  readonly #query: Chain<Asked> | null;

  constructor(path: string, query: Q) {
    super(path);
    this.#query = askedOf(query);
  }
  /**
   * (Its type is what says a route's params to the checkers: nothing else of a route names `A`, and no field may, as a route is a constant of a
   * module that every request of a server reads, which a field typed by a parameter keeps from being read without a lock.)
   */
  said(params: Record<string, string>, search: string): At<A, Q> {
    const at: any = { params, query: readQuery(this.#query, search) };
    return at as At<A, Q>;
  }
  place(params: Record<string, string>, search: string): Place {
    const at = this.said(params, search);
    const query: any = at.query;
    return this.leads(at.params, query as SomeOf<Q>);
  }
  protected leads(params: A, query?: SomeOf<Q>): Place {
    return Place.of<A>(
      this.form,
      params,
      query === undefined ? "" : writeQuery(this.#query, query),
    );
  }
}

/** A route without params: `books.to()`, `books.to({ page: 2 })`. */
export class FixedRoute<Q> extends Route<{}, Q> {
  to(query?: SomeOf<Q>): Place {
    return this.leads({}, query);
  }
}

/** One with params: `book.to({ id })`, `book.to({ id }, { tab: "notes" })`. */
export class RouteWith<A, Q> extends Route<A, Q> {
  to(params: A, query?: SomeOf<Q>): Place {
    return this.leads(params, query);
  }
}

/** What `route` gives for a path with five or more: nothing can be done with it, and the checker's message has this name. */
export class PathWithMoreThanFourParams {}

type Five<P extends string> = P extends `${infer _}:${infer _}:${infer _}:${infer _}:${infer _}:${infer _}` ? true : false;
export type RouteOf<P extends string, Q> = Five<P> extends true ? PathWithMoreThanFourParams : [Names<P>] extends [never] ? FixedRoute<Q> : RouteWith<Params<P>, Q>;

/**
 *     export const books = route("/books", { query: { q: text(), page: number(1) } });
 *     export const book = route("/books/:id");
 *
 * The path is written whole, also for a page in a layout: so one finds it. It begins with one "/" and has no other pattern in it than `:name` for one
 * part and `:name*` for all the rest, else this throws.
 */
export function route<const P extends string, const Q = {}>(
  path: P,
  options?: { query: Q },
): RouteOf<P, Q> {
  const query = (options === undefined ? {} : options.query) as any as Q;
  const made: any =
    path.includes(":") ? new RouteWith<Params<P>, Q>(path, query) : new FixedRoute<Q>(path, query);
  try {
    return made as RouteOf<P, Q>;
  } catch {
    // A path of the type `string` has no params for the checker, whatever stands in it. (Never in a page, which has no types left.)
    throw new Error(
      DEV
        ? `route: "${path}" has params, which only a path that is written out in the call can have`
        : "",
    );
  }
}

/** What a page's component is given: `component<PageProps<typeof book>>(({ props }) => … props.params.id …)`. */
export type PageProps<R> = R extends Route<infer A, infer Q> ? At<A, Q> : never;
export type At<A, Q> = { readonly params: A; readonly query: QueryOf<Q> };
