// web: velvet/web/router in a page. What goes from one place to the next is velvet/router's; here it gets the browser's history, what a page makes its
// elements with, and the code for what is begun unseen, which no other page has.

import { ASKED, baseOf, type Item, type Move, Moves, PageHalf, Router, router, RouterView } from "velvet/router/page";
import type { History, Pages } from "velvet/router/page";
import { BrowserHistory } from "./address";
import { Arrival } from "./arrival";
import "./begun";
import type { Context } from "./cx";
import { child, Child, Part, type N } from "./part";
import { part } from "./place-part";
import { sent } from "./sent";
import type { Cursor } from "./cursor";
import { taking } from "./owner";

export { Link } from "./link";

/** Where each level is, for the focus. */
const places = new WeakMap<Item, Part>();
/** A level's component, and its place noted. */
class LevelPart extends Part {
  private inner: Part;
  constructor(private v: Child, at: Cursor) {
    super();
    this.key = v.key;
    this.inner = part(v.props.level, at);
    places.set(v.props.item as Item, this);
  }
  get first(): N {
    return this.inner.first;
  }
  get last(): N {
    return this.inner.last;
  }
  patch(v: unknown): boolean {
    return v instanceof Child && v.props.item === this.v.props.item;
  }
  end(): void {
    this.inner.end();
  }
}
const Level: any = Object.assign(() => null, { part: LevelPart });

class Half extends PageHalf {
  arrival: Arrival | null = null;
  title: () => string = () => "";

  constructor() {
    super(child as any);
  }
  override around(item: Item): any {
    return child(Level, { item, level: super.around(item) });
  }
  override leaves(): void {
    this.arrival?.leaves();
  }
  override arrives(move: Move, item: Item | null, still: boolean): void {
    this.arrival?.arrives(move, (item && places.get(item)) ?? null, still, this.title());
  }
}

/** `cx`: of the component that provides it, whose app's stores the guards are given, and with which the router ends. Nothing of the browser's is touched: for tests, and a page in a page. */
export const createRouter = (cx: Context, { pages, history }: { pages: Pages; history: History }, half: Half = new Half()): Router => {
  const moves = new Moves(pages, history, half, cx);
  cx.onUnmounted(() => moves.end());
  return new Router(moves);
};

const setup = (cx: Context) => {
  const { props, slots, effect, provide, onUnmounted } = cx;
  const history = new BrowserHistory(baseOf(props.base)), half = new Half();
  const r = createRouter(cx, { pages: props.pages, history }, half), { moves } = r;
  const arrival = (half.arrival = new Arrival(history));
  half.title = () => r.title;
  // A server asked its guards before it wrote the page that is taken over now.
  moves.taken = taking !== null;
  moves.refused = moves.taken && sent(ASKED)?.value === "missing";
  provide(router as any, r);
  effect(() => {
    const { title } = r;
    if (title !== "") document.title = title;
  });
  // Only while something isn't saved: a page that always listens isn't kept by a browser for a quick back.
  effect((onCleanup) => {
    if (!moves.unsaved) return;
    const asks = (e: Event): void => { if (moves.unsaved) e.preventDefault(); };
    addEventListener("beforeunload", asks);
    onCleanup(() => removeEventListener("beforeunload", asks));
  });
  onUnmounted(() => arrival.end());
  return () => slots.default?.() ?? child(RouterView, {});
};
export const RouterProvider: any = Object.assign(() => null, { setup });
