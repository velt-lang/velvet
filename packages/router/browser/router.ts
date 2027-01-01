// velvet/router (internal): the page's `router` and `RouterView`, in the same words and by the same rules as src/router.velt and src/view.velt. The
// view is a stub, and nothing provides a `Router` yet.

import { defineInjectable } from "velvet/core";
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
/** A target's `RouterProvider` provides it; without one `inject(router)` throws and says so. */
export const router: Injectable<Router> = defineInjectable<Router>("router");
export const RouterView = (_props: {}): Part => {
  throw new Error("stub: lane router");
};
export type LinkProps = { to: Place; replace?: boolean; scroll?: boolean; within?: boolean } & Define.Slot<"default">;
export type RouterProviderProps = { pages: Pages } & Define.Slot<"default">;
