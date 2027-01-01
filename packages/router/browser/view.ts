// velvet/router in a page: what src/view.velt is there, in the same words: a page's component gives what it shows, and Velt's writes it.

import { component, defineInjectable } from "velvet/core";
import type { Child, Define, Injectable } from "velvet/core";
import { Half } from "../src/moves";
import type { Place } from "../src/route";
import { router } from "../src/router";
import { startedBy, Seat } from "../src/seat";
import type { Item } from "../src/seat";
import type { Pages } from "./pages";

const holder: Injectable<Item> = defineInjectable<Item>("router level");

/** `tag`: what JSX makes of a component and its props, which the page's own half has. */
export class PageHalf extends Half {
  constructor(private readonly made: (show: any, props: any) => Child) {
    super();
  }
  override get stays(): boolean {
    return true;
  }
  override tag(show: any, props: any): Child {
    return this.made(show, props);
  }
  override says(it: any): Child {
    return it;
  }
  override around(item: Item): Child {
    return this.made(Around, { item });
  }
  override inside(): Child {
    return this.made(Inside, {});
  }
}

const Around = component<{ item: Item }>(({ props, provide, errorScope, onMounted, onUpdated }) => {
  const { item } = props, { moves, failed: fallback } = item;
  provide(router, item.router);
  provide(holder, item);
  if (fallback !== undefined) errorScope({ fallback });
  onMounted(() => moves.tell(item));
  onUpdated(() => moves.tell());
  return () => item.shown();
});

/** `off`: the seat isn't there any more. */
const showing = ({ effect, onUnmounted }: { effect(run: () => void): void; onUnmounted(run: () => void): void }, seat: Seat, off: () => void): void => {
  effect(() => seat.look());
  onUnmounted(() => {
    seat.end();
    off();
  });
};

const Inside = component((cx) => {
  const item = cx.inject(holder), { moves } = item;
  const seat = (item.seat = new Seat(moves, item.router, item.depth + 1, startedBy(cx.out.begins())));
  showing(cx, seat, () => { if (item.seat === seat) item.seat = null; });
  seat.first();
  return () => seat.shows.value;
});

/** The key under which a server tells what its guards said. */
export const ASKED = "velvet/router";

export const RouterView = component((cx) => {
  const r = cx.inject(router), { moves } = r;
  const seat = (moves.root = new Seat(moves, r, 0, startedBy(cx.out.begins())));
  moves.fault.value = null;
  showing(cx, seat, () => { if (moves.root === seat) moves.root = null; });
  if (moves.opened()) seat.first();
  return () => {
    const { value: fault } = moves.fault;
    if (fault !== null) throw fault;
    return seat.shows.value;
  };
});

export type LinkProps = { to: Place; replace?: boolean; scroll?: boolean; within?: boolean } & Define.Slot<"default">;
export type RouterProviderProps = { pages: Pages } & Define.Slot<"default">;
