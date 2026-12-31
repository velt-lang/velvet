// The names of velvet/router for the page's half, which is TypeScript: the same words and rules as src/*.velt, where they are explained.
// common/types/both/ holds files that both check.

import type { Child, Injectable, Part, StoreContext, Tag } from "velvet/core";
import type { Define } from "velvet/core";

export type Names<P extends string> = P extends `${string}:${infer N}/${infer R}` ? Bare<N> | Names<R> : P extends `${string}:${infer N}` ? Bare<N> : never;
type Bare<N extends string> = N extends `${infer M}*` ? M : N;
export type Params<P extends string> = { readonly [K in Names<P>]: string };

export declare class Field<T> {
  readonly usual: T;
  readonly read: (all: readonly string[]) => T | undefined;
  readonly write: (value: T) => string[];
  constructor(usual: T, read: (all: readonly string[]) => T | undefined, write: (value: T) => string[]);
}
export declare function text(usual?: string): Field<string>;
export declare function number(usual?: number): Field<number>;
export declare function flag(usual?: boolean): Field<boolean>;
export declare function texts(): Field<readonly string[]>;
export declare function oneOf<const T extends string>(usual: T, ...others: T[]): Field<T>;
export type QueryOf<Q> = { readonly [K in keyof Q]: Q[K] extends Field<infer T> ? T : never };
export type SomeOf<Q> = { readonly [K in keyof Q]?: Q[K] extends Field<infer T> ? T : never };

export declare class Place {
  private constructor(href: string);
  private readonly __place: true;
  readonly href: string;
  static of<A, Q>(route: Route<A, Q>, params: A, query?: SomeOf<Q>): Place;
  at(id: string): Place;
}
export declare abstract class Route<A, Q> {
  private readonly __params: A;
  readonly path: string;
  readonly query: Q;
}
export declare class FixedRoute<Q> extends Route<{}, Q> {
  to(query?: SomeOf<Q>): Place;
}
export declare class RouteWith<A, Q> extends Route<A, Q> {
  to(params: A, query?: SomeOf<Q>): Place;
}
export declare class PathWithMoreThanFourParams { private readonly __path: true }
type Five<P extends string> = P extends `${string}:${string}:${string}:${string}:${string}:${string}` ? true : false;
export type RouteOf<P extends string, Q> = Five<P> extends true ? PathWithMoreThanFourParams : [Names<P>] extends [never] ? FixedRoute<Q> : RouteWith<Params<P>, Q>;
export declare function route<const P extends string, const Q = {}>(path: P, options?: { query: Q }): RouteOf<P, Q>;
export type At<A, Q> = { readonly params: A; readonly query: QueryOf<Q> };
export type PageProps<R> = R extends Route<infer A, infer Q> ? At<A, Q> : never;

/** (A page has one target: no `Out` is in these.) */
export type Shows<P> = (props: P) => Part;
export type Answer = Place | "missing" | null;
export type Guard<T> = (to: T, stores: StoreContext) => Answer | Promise<Answer>;
export type Failed = (error: Error, retry: () => void) => Child;
export type PageOptions<A, Q> = {
  title?: string | ((at: At<A, Q>) => string);
  beforeEnter?: Guard<At<A, Q>>;
  failed?: Failed;
};
export interface Entry { readonly __entry: true }
export declare function page<A, Q>(route: Route<A, Q>, show: Shows<{}> | Shows<At<A, Q>>, options?: PageOptions<A, Q>): Entry;
export type LayoutProps<R = null> = Define.Slot<"default"> & (R extends Route<infer A, infer _> ? { readonly params: A } : {});
export type LayoutOptions = { failed?: Failed; missing?: () => Child };
export declare function layout(show: Shows<Tag<LayoutProps>>, inside: readonly Entry[], options?: LayoutOptions): Entry;
export declare function layout<A, Q>(
  route: Route<A, Q>,
  show: Shows<Tag<Define.Slot<"default"> & { readonly params: A }>>,
  inside: readonly Entry[],
  options?: LayoutOptions,
): Entry;
export declare function moved<A, Q>(from: Route<A, Q>, to: (at: At<A, Q>) => Place): Entry;
export type PagesOptions = { missing?: Shows<{}>; failed?: Failed };
export interface Pages { readonly entries: readonly Entry[]; readonly options: PagesOptions }
export declare function pages(entries: readonly Entry[], options?: PagesOptions): Pages;

export declare abstract class History {
  abstract get address(): string;
  abstract get canGoBack(): boolean;
  abstract push(address: string): void;
  abstract replace(address: string): void;
  abstract go(by: number): void;
  abstract listen(run: (address: string) => void): () => void;
  abstract href(address: string): string;
  answer(status: number, to: string | null): void;
}
export declare class MemoryHistory extends History {
  constructor(start?: string);
  get address(): string;
  get canGoBack(): boolean;
  push(address: string): void;
  replace(address: string): void;
  go(by: number): void;
  listen(run: (address: string) => void): () => void;
  href(address: string): string;
}

export type Way = "start" | "push" | "replace" | "back" | "forward";
export type Move = { readonly to: Place; readonly from: Place | null; readonly way: Way };
export interface Router {
  readonly place: Place;
  at<A, Q>(route: Route<A, Q>): At<A, Q> | null;
  isAt(place: Place, within?: boolean): boolean;
  readonly pending: boolean;
  title: string;
  push(to: Place): void;
  replace(to: Place): void;
  settled(): Promise<void>;
  back(): void;
  forward(): void;
  readonly canGoBack: boolean;
  missing(): Child;
  redirect(to: Place): Child;
  resolve(address: string): Place | null;
  beforeLeave(unsaved: () => boolean, may: () => boolean | Promise<boolean>): () => void;
  beforeEach(guard: Guard<Move>): () => void;
  afterEach(run: (move: Move) => void): () => void;
}
export declare const router: Injectable<Router>;
export declare const RouterView: (props: {}) => Part;
export type LinkProps = { to: Place; replace?: boolean; scroll?: boolean; within?: boolean } & Define.Slot<"default">;
export type RouterProviderProps = { pages: Pages } & Define.Slot<"default">;
