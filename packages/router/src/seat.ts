// router (internal): `Seat`, a place where a level is shown, `RouterView` or a layout's slot, and `Item`, the level that stands there. They hang in each
// other from the outermost in, and who ends takes its part out: nothing may hold what holds it.

import { Signal } from "velvet/core";
import type { Begun, Child } from "velvet/core";
import type { Moves } from "./moves";
import { Router } from "./router";
import type { Level, Spot } from "./spot";

/** What `Out.begins()` gives for something, as far as a change needs it. */
export type Started = {
  readonly ready: () => boolean;
  readonly end: () => void;
  readonly shown: Child;
};
export type Begins = (child: Child) => Started;

export function startedBy(begin: (child: Child) => Begun): Begins {
  return (child) => {
    const begun = begin(child);
    return { ready: () => begun.ready, end: () => begun.end(), shown: begun };
  };
}

/** A level as it is shown. */
export class Item {
  readonly moves: Moves;
  readonly level: Level;
  readonly depth: number;
  /** What `inject(router)` is in it: until it is shown, that one stands at the next place already. */
  readonly router: Router;
  /** What a page is given; only the query may become another one. */
  readonly at: Signal<any>;
  /** The last level: the page, or what says that nobody has it. */
  readonly isPage: boolean;
  /** `(error, retry) => …`, shown in its place when it fails: the page's own, else that of the nearest layout around it, else the table's, else `undefined`. */
  readonly failed: any;
  /** Of a layout: where it shows the next level; null while it shows none. */
  seat: Seat | null = null;

  constructor(moves: Moves, spot: Spot, depth: number, router: Router) {
    this.moves = moves;
    this.level = spot.levels[depth];
    this.depth = depth;
    this.router = router;
    this.at = new Signal<any>(spot.at);
    this.isPage = depth === spot.levels.length - 1;
    this.failed = failedOf(spot.levels, depth, moves.all.options.failed);
  }

  /** The app is at `to`: this level stays there, or ends in this same turn. */
  follow(to: Spot): void {
    if (
      this.isPage && this.depth === to.levels.length - 1 && to.levels[this.depth].isSame(this.level)
    ) {
      this.at.value = to.at;
    }
  }

  /** What it shows, with its props. */
  shown(): Child {
    const { level: { line, params }, moves: { half, all } } = this;
    if (line === null) {
      return this.router.lost();
    }
    const { show } = line;
    return this.isPage
      ? half.tag(show, this.at.value)
      : half.tag(show, { params, children: half.inside() });
  }
}

function failedOf(levels: readonly Level[], depth: number, last: any): any {
  const own: any = depth === levels.length - 1 ? levels[depth].line?.options?.failed : undefined;
  if (own !== undefined) {
    return own;
  }
  for (let i = depth - 1; i >= 0; i--) {
    const around: any = levels[i].line?.options?.failed;
    if (around !== undefined) {
      return around;
    }
  }
  return last;
}

export class Seat {
  readonly moves: Moves;
  readonly depth: number;
  /** That of the level around it. */
  readonly router: Router;
  /** What `Out.begins()` gave where it stands. */
  readonly begins: Begins;
  item: Item | null = null;
  readonly shows: Signal<Child> = new Signal<Child>(null);
  /** What is begun here and isn't ready yet. */
  readonly waits: Signal<Started | null> = new Signal<Started | null>(null);

  constructor(moves: Moves, router: Router, depth: number, begins: Begins) {
    this.moves = moves;
    this.router = router;
    this.depth = depth;
    this.begins = begins;
  }

  /** Its level in `next`, which is begun unseen; null: in the place where the level around it is. */
  itemOf(next: Spot | null): Item {
    return new Item(
      this.moves,
      next ?? this.router.spot(),
      this.depth,
      next === null ? this.router : new Router(this.moves, next),
    );
  }

  show(item: Item, child: Child): void {
    this.waits.value = null;
    this.item = item;
    // (A level that is made inside of what is still unseen has the router of that: it goes on standing ahead.)
    if (item.router !== this.router) {
      item.router.shown();
    }
    this.shows.value = child;
  }
  /** The level that the router stands at, with nothing before it that could stay meanwhile. */
  first(): void {
    const item = this.itemOf(null);
    this.show(item, this.moves.half.around(item));
  }

  /** In an effect: whether what waits is ready. */
  look(): void {
    if (this.waits.value?.ready() ?? false) {
      this.moves.arrived();
    }
  }

  end(): void {
    if (this.waits.peek() !== null) {
      this.waits.value = null;
      this.moves.giveUp();
    }
    this.item = null;
    this.shows.value = null;
  }
}
