// web: velvet/web/router in a page. What goes from one place to the next is velvet/router's; here it gets the browser's history, what a page makes its
// elements with, and the code for what is begun unseen, which no other page has.

import { ASKED, baseOf, type Item, type Move, Moves, PageHalf, Router, router, RouterView } from "velvet/router/page";
import type { History, Pages, Tabled } from "velvet/router/page";
import { BrowserHistory } from "./address";
import { Arrival } from "./arrival";
import "./begun";
import type { Context } from "velvet/core/page/cx";
import { ChildPart } from "velvet/core/page/component";
import { child, Child, type Part } from "velvet/core/page/part";
import { sent } from "velvet/core/page/sent";
import type { Cursor } from "./cursor";
import { taking } from "velvet/reactive/page/owner";

export { Link } from "./link";

/** Where each level is, for the focus. */
const places = new WeakMap<Item, Part>();
/** A level's component, and its place noted. Another level is another part: nothing of the one before is used again. */
class LevelPart extends ChildPart {
  private item: unknown;
  constructor(v: Child, at: Cursor) {
    super(v, at);
    this.item = v.props.item;
    places.set(v.props.item as Item, this);
  }
  override patch(v: unknown): boolean {
    return v instanceof Child && v.props.item === this.item && super.patch(v);
  }
}

/** What an app does around a change: web-router/src/provider.velt says it. */
type Change = (show: () => void, move: Move) => void;

/** So long (ms) an app has to show a change: a little longer than a browser gives its own transition. */
const LATE = 5000;

/** (Exported for tests, which hand one to `createRouter`.) */
export class Half extends PageHalf {
  arrival: Arrival | null = null;
  change: Change | undefined;
  /** Shows what an app never did. */
  private late: number | undefined;

  constructor() {
    super(child as any);
  }
  override around(item: Item): any {
    const level: any = super.around(item);
    level.c.part = LevelPart;
    return level;
  }
  override told(): any {
    return this.arrival && taking && sent(ASKED)?.value;
  }
  override changes(show: (() => void) | null, move: Move | null): void {
    const { change } = this;
    clearTimeout(this.late);
    if (!change || !move?.from || !show) return show?.();
    this.late = setTimeout(show, LATE);
    // (Async, so that what it throws at once and what it refuses later are one. A second `show` does nothing.)
    (async () => change(show, move))().catch((e) => { show(); reportError(e); });
  }
  override leaves(): void {
    this.arrival?.leaves();
  }
  override arrives(move: Move, item: Item | null, still: boolean): void {
    this.arrival?.arrives(move, (item && places.get(item)) ?? null, still);
  }
}

/** `cx`: of the component that provides it, whose app's stores the guards are given, and with which the router ends. Nothing of the browser's is touched: for tests, and a page in a page. */
export const createRouter = (cx: Context, { pages, history }: { pages: Pages; history: History }, half: Half = new Half()): Router => {
  const moves = new Moves(pages as unknown as Tabled, history, half, cx);
  cx.onUnmounted(() => moves.end());
  return new Router(moves);
};

const setup = (cx: Context) => {
  const { props, slots, effect, provide, onUnmounted } = cx;
  const history = new BrowserHistory(baseOf(props.base)), half = new Half();
  half.change = props.change;
  const r = createRouter(cx, { pages: props.pages, history }, half), { moves } = r;
  const arrival = (half.arrival = new Arrival(history, () => r.title));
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
