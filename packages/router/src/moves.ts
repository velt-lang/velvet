// router (internal): `Moves`, how one gets from a page to the next: who is asked, what is begun, and when it is shown. One for each request, page or window.
// It knows no target: `Half` is what each half gives it.

import { Signal, untrack } from "velvet/core";
import type { Child } from "velvet/core";
import type { Guard, Move, Way } from "./guard";
import type { History } from "./history";
import { MOST } from "./resolve";
import type { Item, Seat, Started } from "./seat";
import { lostAt, Spot, spotAt } from "./spot";
import type { Table } from "./table";

/** What a page's half and Velt's do each in their way. */
export abstract class Half {
  /** Whether what is shown stays and follows. On a server nothing is begun and nobody leaves. */
  abstract get stays(): boolean;
  /** `show` with these props, as something to show. */
  abstract tag(show: any, props: any): Child;
  /** What a function of the table gave, as something to show. */
  abstract says(it: any): Child;
  /** The component around a level: see `Item`. */
  abstract around(item: Item): Child;
  /** What a layout has in its slot: the next level. */
  abstract inside(): Child;
  /** The page one is at is about to change; what is on the screen is still the old one. */
  leaves(): void {}
  /**
   * What is new is in its place: `item` is the outermost level of it, null where only the query or the `#id` is another one. `still`: the page stays
   * scrolled as it is.
   */
  arrives(move: Move, item: Item | null, still: boolean): void {}
}

/** An app's table, as it is without types. */
export type All = { readonly table: Table; readonly options: any };

/** Somebody who has to be asked before one leaves. */
type Leaving = { readonly unsaved: () => boolean; readonly may: () => boolean | Promise<boolean> };

/** What is begun and waits for its data. */
type Under = {
  readonly seat: Seat;
  readonly item: Item;
  readonly begun: Started;
  readonly to: Spot;
  readonly way: Way;
  readonly still: boolean;
};

export class Moves {
  readonly all: All;
  readonly history: History;
  readonly half: Half;
  /** What a guard finds the app's stores with. */
  readonly stores: any;
  /** Where one is. */
  readonly now: Signal<Spot>;
  /** A change is under way. */
  readonly under: Signal<boolean> = new Signal<boolean>(false);
  /** What a guard threw: for the error scope around the pages. */
  readonly fault: Signal<Error | null> = new Signal<Error | null>(null);
  /** Where the outermost level is shown; null: nowhere yet. */
  root: Seat | null = null;
  before: Guard<Move>[] = [];
  /** (Followed, for who wants to know whether something isn't saved.) */
  readonly leaving: Signal<readonly Leaving[]> = new Signal<readonly Leaving[]>([]);
  after: ((move: Move) => void)[] = [];
  /** A server has asked for the first page already, and wrote what is taken over now. */
  taken: boolean = false;
  /** Whether the first page has been let in. */
  #open: boolean = false;
  #turn: number = 0;
  #waits: Under | null = null;
  /** Whom `afterEach` hasn't told yet. */
  #told: Move | null = null;
  /** For that move: the page stays scrolled as it is. */
  #still: boolean = false;
  #settled: (() => void)[] = [];
  /** The addresses that the history will tell of because of what was done here. */
  #own: string[] = [];
  #unheard: (() => void) | null = null;

  constructor(all: All, history: History, half: Half, stores: any) {
    this.all = all;
    this.history = history;
    this.half = half;
    this.stores = stores;
    this.now = new Signal<Spot>(spotAt(all.table, history.address, null));
  }

  /** The first page may be shown: who stands around the pages has been set up, and has said what it asks. True: now. */
  open(): boolean {
    if (this.#open) {
      return true;
    }
    if (this.half.stays && this.#unheard === null) {
      this.#unheard = listened(this.history, this);
    }
    const first = this.now.peek();
    if (!this.taken && this.#asks(first, null)) {
      void this.#change(first, "start");
      return false;
    }
    this.#show(first, "start", false);
    return true;
  }

  /** `still`: the page stays scrolled as it is. */
  go(address: string, way: Way, still: boolean = false): void {
    const to = spotAt(this.all.table, address, this.now.peek());
    void this.#change(to, way, null, still);
  }

  settled(): Promise<void> {
    return new Promise<void>((done) => {
      if (this.under.peek()) {
        this.#settled.push(done);
      } else {
        done();
      }
    });
  }

  /** What is begun has its data. */
  arrived(): void {
    const waits = this.#waits;
    if (waits !== null) {
      this.#waits = null;
      this.#show(waits.to, waits.way, waits.still, waits.seat, waits.item, waits.begun.shown);
    }
  }

  /** What is new stands in its place: `item`, where a level is. */
  tell(item: Item | null = null): void {
    const move = this.#told;
    this.#told = null;
    if (move !== null) {
      this.half.arrives(move, item, this.#still);
      for (const run of [...this.after]) {
        run(move);
      }
    }
  }

  /** Who began something is gone, or the whole app. */
  giveUp(): void {
    this.#turn += 1;
    this.#drop();
    this.#rest();
  }

  end(): void {
    this.giveUp();
    this.#unheard?.();
    this.#unheard = null;
    this.root = null;
    this.before = [];
    this.leaving.value = [];
    this.after = [];
  }

  #drop(): void {
    const waits = this.#waits;
    this.#waits = null;
    waits?.begun.end();
  }

  #rest(): void {
    this.under.value = false;
    const all = this.#settled;
    this.#settled = [];
    for (const done of all) {
      done();
    }
  }

  /** The history went by itself. What has to be asked first is asked where one was: a browser can't be stopped, only sent back. */
  heard(address: string, by: number): void {
    if (this.#own.length > 0 && this.#own[0] === address) {
      this.#own = this.#own.slice(1);
      return;
    }
    const way: Way = by < 0 ? "back" : "forward";
    const from = this.now.peek();
    const to = spotAt(this.all.table, address, from);
    if (!this.#unsaved(to)) {
      void this.#change(to, way);
      return;
    }
    this.#walk(from.place.href, -by);
    void this.#change(to, way, { address, by });
  }

  /** By steps of the history, without anybody hearing of it. */
  #walk(address: string, by: number): void {
    this.#own = [...this.#own, address];
    this.history.go(by);
  }

  /** Whether something isn't saved, whoever says so. */
  get unsaved(): boolean {
    return this.leaving.value.some((l) => l.unsaved());
  }

  #unsaved(to: Spot): boolean {
    return this.#ends(to) && this.unsaved;
  }

  /** Whether a level ends on the way there. Where only the query is another one, or the `#id`, nobody leaves. */
  #ends(to: Spot): boolean {
    return this.#open && this.now.peek().common(to) < to.levels.length;
  }

  /** Whether anybody is asked on the way to `to`. */
  #asks(to: Spot, from: Spot | null): boolean {
    return this.before.length > 0 ||
      (from === null || from.common(to) < to.levels.length) && enterOf(to) !== undefined;
  }

  /** `walk`: the steps of the history that lead there, which aren't gone yet. */
  async #change(
    first: Spot,
    way: Way,
    walk: { address: string; by: number } | null = null,
    still: boolean = false,
  ): Promise<void> {
    this.#drop();
    this.#turn += 1;
    const turn = this.#turn;
    const from = this.#open ? this.now.peek() : null;
    if (from !== null && from.place.href === first.place.href) {
      this.#rest();
      return;
    }
    this.under.value = true;
    try {
      if (this.#unsaved(first) && !(await this.#mayLeave(turn))) {
        if (turn === this.#turn) {
          this.#rest();
        }
        return;
      }
      const to = this.#asks(first, from) ? await this.#asked(first, from, way, turn) : first;
      if (turn !== this.#turn) {
        return;
      }
      if (walk !== null) {
        this.#walk(walk.address, walk.by);
      }
      this.#begin(to, way, from, still);
    } catch (e) {
      if (turn === this.#turn) {
        this.fault.value = e instanceof Error ? e : new Error(`${e}`);
        this.#rest();
      }
    }
  }

  async #mayLeave(turn: number): Promise<boolean> {
    for (const { unsaved, may } of [...this.leaving.peek()]) {
      if (unsaved()) {
        const said: any = may();
        const yes: any = said instanceof Promise ? await said : said;
        if (yes !== true || turn !== this.#turn) {
          return false;
        }
      }
    }
    return true;
  }

  /** Where the guards let one go. (When another change came first nobody wants to know.) */
  async #asked(first: Spot, from: Spot | null, way: Way, turn: number): Promise<Spot> {
    let to = first;
    let last = first;
    for (let sent: number = 0; sent <= MOST; sent++) {
      const answer = await this.#answer(to, from, way, turn);
      if (answer === null || turn !== this.#turn) {
        return to;
      }
      if (answer === "missing") {
        return lostAt(this.all.table, to.place.href, from);
      }
      last = to;
      to = spotAt(this.all.table, answer.place.href, from);
      if (from !== null && to.place.href === from.place.href) {
        return to;
      }
    }
    throw new Error(
      `router: guards send on without an end, from "${last.place.href}" to "${to.place.href}"`,
    );
  }

  /** What the first guard says that has something against it. (A place in an object: a class is no part of a union with texts here.) */
  async #answer(to: Spot, from: Spot | null, way: Way, turn: number): Promise<any> {
    const move: Move = { to: to.place, from: from?.place ?? null, way };
    for (const guard of [...this.before]) {
      const said: any = guard(move, this.stores);
      const answer: any = said instanceof Promise ? await said : said;
      if (answer !== null || turn !== this.#turn) {
        return answer === "missing" || answer === null ? answer : { place: answer };
      }
    }
    const enter: any =
      from === null || from.common(to) < to.levels.length ? enterOf(to) : undefined;
    if (enter === undefined) {
      return null;
    }
    const said: any = enter(to.at, this.stores);
    const answer: any = said instanceof Promise ? await said : said;
    return answer === "missing" || answer === null ? answer : { place: answer };
  }

  /** The outermost level that is another one begins what is new. Where nobody shows that level nothing is begun, and it finds its own when it comes. */
  #begin(to: Spot, way: Way, from: Spot | null, still: boolean): void {
    if (from !== null && from.place.href === to.place.href) {
      if (way === "back" || way === "forward") {
        this.history.replace(to.place.href);
      }
      this.#rest();
      return;
    }
    const same = from === null ? 0 : from.common(to);
    let seat = same === to.levels.length ? null : this.root;
    for (let i: number = 0; i < same && seat !== null; i++) {
      seat = seat.item?.seat ?? null;
    }
    if (seat === null) {
      this.#show(to, way, still);
      if (this.#nobodyTells(to)) {
        this.tell();
      }
      return;
    }
    if (from === null) {
      // Nothing stands there yet that could stay meanwhile.
      this.#show(to, way, still, seat);
      return;
    }
    const item = seat.itemOf(to);
    const begun = seat.begins(this.half.around(item));
    this.#waits = { seat, item, begun, to, way, still };
    if (untrack(() => begun.ready())) {
      this.arrived();
    } else {
      seat.waits.value = begun;
    }
  }

  /** The address, the place and the levels, in one turn. */
  #show(
    to: Spot,
    way: Way,
    still: boolean,
    seat: Seat | null = null,
    item: Item | null = null,
    begun: Child = null,
  ): void {
    this.tell();
    const from = this.#open ? this.now.peek() : null;
    if (from !== null) {
      this.half.leaves();
    }
    const { href } = to.place;
    if (way === "push") {
      this.history.push(href);
    } else if (this.history.address !== href && href !== "") {
      this.history.replace(href);
    }
    this.#open = true;
    this.now.value = to;
    for (let at = this.root?.item ?? null; at !== null; at = at.seat?.item ?? null) {
      at.follow(to);
    }
    if (seat !== null) {
      const now = item ?? seat.itemOf(null);
      seat.show(now, item === null ? this.half.around(now) : begun);
    }
    this.#still = still;
    this.#told = { to: to.place, from: from?.place ?? null, way };
    this.#rest();
  }

  /** Whether no level is there that says when the change has been shown. */
  #nobodyTells(to: Spot): boolean {
    let at = this.root?.item ?? null;
    let n: number = 0;
    for (; at !== null; at = at.seat?.item ?? null) {
      n += 1;
    }
    return n < to.levels.length;
  }
}

function listened(history: History, by: Moves): () => void {
  return history.listen((address, steps) => by.heard(address, steps));
}

/** The page's own guard. */
function enterOf(to: Spot): any {
  return to.found.page?.options?.beforeEnter;
}
