// velvet/router in a page: what src/view.velt is there, in the same words: a page's component gives what it shows, and Velt's writes it.

import { component, defineInjectable } from "velvet/core";
import type { Child, Define, Injectable } from "velvet/core";
import { Half } from "../src/moves";
import type { Place } from "../src/route";
import { router } from "../src/router";
import { startedBy, Seat } from "../src/seat";
import type { Item } from "../src/seat";
import type { Pages } from "./pages";

const holder: Injectable<Item> = defineInjectable<Item>("the router's level around this one");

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

const Inside = component(({ inject, out, effect, onUnmounted }) => {
  const item = inject(holder), { moves } = item;
  const seat = (item.seat = new Seat(moves, item.router, item.depth + 1, startedBy(out.begins())));
  effect(() => seat.look());
  onUnmounted(() => {
    seat.end();
    if (item.seat === seat) item.seat = null;
  });
  const first = seat.itemOf(null);
  seat.show(first, moves.half.around(first));
  return () => seat.shows.value;
});

/** The key under which a server tells what its guards said. */
export const ASKED = "velvet/router";

export const RouterView = component(({ inject, out, effect, onUnmounted }) => {
  const r = inject(router), { moves } = r;
  const seat = (moves.root = new Seat(moves, r, 0, startedBy(out.begins())));
  moves.fault.value = null;
  effect(() => seat.look());
  onUnmounted(() => {
    seat.end();
    if (moves.root === seat) moves.root = null;
  });
  if (moves.open()) {
    const first = seat.itemOf(null);
    seat.show(first, moves.half.around(first));
  }
  return () => {
    const { value: fault } = moves.fault;
    if (fault !== null) throw fault;
    return seat.shows.value;
  };
});

export type LinkProps = { to: Place; replace?: boolean; scroll?: boolean; within?: boolean } & Define.Slot<"default">;
export type RouterProviderProps = { pages: Pages } & Define.Slot<"default">;
