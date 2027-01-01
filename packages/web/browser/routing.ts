// web: a router for a page. What goes from one place to the next is velvet/router's; here it gets what a page makes its elements with, and the code for what is
// begun unseen, which no other page has.

import { Moves, PageHalf, Router } from "velvet/router/page";
import type { History, Pages } from "velvet/router/page";
import "./begun";
import type { Context } from "./cx";
import { child } from "./part";

/** `cx`: of the component that provides it: the guards are given its app's stores, and with it the router ends. */
export const createRouter = (cx: Context, { pages, history }: { pages: Pages; history: History }): Router => {
  const moves = new Moves(pages, history, new PageHalf(child as any), cx);
  cx.onUnmounted(() => moves.end());
  return new Router(moves);
};
