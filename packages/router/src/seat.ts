// router (internal): `Seat`, a place where a level is shown, `RouterView` or a layout's slot, and `Item`, the level that stands there. They hang in each
// other from the outermost in, and who ends takes its part out: nothing may hold what holds it.

import { Signal } from "velvet/core";
import type { Begun, Child } from "velvet/core";
import type { Moves } from "./moves";
import { Router } from "./router";
import type { Level, Spot } from "./spot";

export type Failed = (error: Error, retry: () => void) => Child;

/** A level as it is shown. */
export class Item {
  readonly moves: Moves;
  readonly level: Level;
  readonly depth: number;
  /** What `inject(router)` is in it: until it is shown, that one stands at the next place already. */
  readonly router: Router;
  /** What a page is given; only the query may become another one. */
  readonly at: Signal<any>;
  /** Of a layout: where it shows the next level; null while it shows none. */
  seat: Seat | null = null;

  constructor(moves: Moves, spot: Spot, depth: number, router: Router) {
    this.moves = moves;
    this.level = spot.levels[depth];
    this.depth = depth;
    this.router = router;
    this.at = new Signal<any>(spot.at);
  }

  /** The app is at `to`: this level stays there, or ends in this same turn. */
  follow(to: Spot): void {
    if (this.depth === to.levels.length - 1 && to.levels[this.depth].isSame(this.level)) {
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
  get isPage(): boolean {
    return this.depth === this.router.spot().levels.length - 1;
  }

  /** What is shown in its place when it fails: the page's own, else that of the nearest layout around it, else the table's. */
  failed(): Failed | undefined {
    const { levels } = this.router.spot();
    const own: any = this.isPage ? this.level.line?.options?.failed : undefined;
    if (own !== undefined) {
      return own as Failed;
    }
    for (let i = this.depth - 1; i >= 0; i--) {
      const around: any = levels[i].line?.options?.failed;
      if (around !== undefined) {
        return around as Failed;
      }
    }
    const last: any = this.moves.all.options.failed;
    return last === undefined ? undefined : (last as Failed);
  }
}

export class Seat {
  readonly moves: Moves;
  readonly depth: number;
  /** That of the level around it. */
  readonly router: Router;
  /** What `Out.begins()` gave where it stands. */
  readonly begins: (child: Child) => Begun;
  item: Item | null = null;
  readonly shows: Signal<Child> = new Signal<Child>(null);
  /** What is begun here and isn't ready yet. */
  readonly waits: Signal<Begun | null> = new Signal<Begun | null>(null);

  constructor(moves: Moves, router: Router, depth: number, begins: (child: Child) => Begun) {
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
    item.router.shown();
    this.shows.value = child;
  }

  /** In an effect: whether what waits is ready. */
  look(): void {
    if (this.waits.value?.ready ?? false) {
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
