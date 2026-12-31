// What of velvet/router the page's half has as types alone, until its code is there: the same words and rules as src/router.velt and src/view.velt.

import type { Child, Define, Injectable, Part } from "velvet/core";
import type { At, Place, Route } from "../src/route";
import type { Guard, Pages } from "./pages";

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
