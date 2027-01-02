// router (internal): `Moves`, how one gets from a page to the next: who is asked, what is begun, and when it is shown. One for each request, page or window.
// It knows no target: `Half` is what each half gives it.

import { Signal, untrack } from "velvet/core";
import { DEV } from "velvet/core/target";
import type { Child } from "velvet/core";
import type { Usual } from "./entry";
import type { Guard, Move, Way } from "./guard";
import type { History } from "./history";
import type { Item, Seat } from "./seat";
import { Spot } from "./spot";
import { Steps } from "./steps";
import { MOST, type Found, type Table } from "./table";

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
  /**
   * What a server's guards said of the first page, which is taken over now: "in" or "missing". Anything else is no answer, and they are asked here: there was no
   * server, they failed there, or they sent elsewhere when the page was on its way already.
   */
  told(): any {
    return null;
  }
  /**
   * Shows another page, or the same with another query: `show`, now or in a moment. One that is called when another change has come first does nothing. Null: what
   * was asked last is over, shown or given up. (A first page has no `from`, and nothing stood there before it.)
   */
  changes(show: (() => void) | null, move: Move | null): void {
    show?.();
  }
  /** The page one is at is about to change; what is on the screen is still the old one. */
  leaves(): void {}
  /**
   * What is new is in its place: `item` is the outermost level of it, null where only the query or the `#id` is another one. `still`: the page stays
   * scrolled as it is.
   */
  arrives(move: Move, item: Item | null, still: boolean): void {}
}

/** An app's table, as it is without types. */
export type All = { readonly table: Table; readonly options: Usual };

/** Somebody who has to be asked before one leaves. */
export type Leaving = {
  readonly unsaved: () => boolean;
  readonly may: () => boolean | Promise<boolean>;
};

/** What is under way to be shown: once it has its data, or not at all. */
type Under = {
  /** Null: it has them, and the target is asked to show it. */
  move: Move | null;
  readonly show: () => void;
  /** It is given up: what was begun for it ends. */
  readonly end: () => void;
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
  readonly under: Signal<boolean>;
  /** What a guard threw: for the error scope around the pages. */
  readonly fault: Signal<Error | null>;
  /** Where the outermost level is shown; null: nowhere yet. */
  root: Seat | null = null;
  readonly before: Signal<readonly Guard<Move>[]>;
  /** (Followed, for who wants to know whether something isn't saved.) */
  readonly leaving: Signal<readonly Leaving[]>;
  readonly after: Signal<readonly ((move: Move) => void)[]>;
  #ended: boolean = false;
  /** Whether the first page has been let in. */
  isOpen: boolean = false;
  #turn: number = 0;
  #waits: Under | null = null;
  /** Whom `afterEach` hasn't told yet. */
  #told: Move | null = null;
  /** For that move: the page stays scrolled as it is. */
  #still: boolean = false;
  #telling: boolean = false;
  /** What an `afterEach` asked for. */
  #next: (() => void) | null = null;
  #settled: (() => void)[] = [];
  readonly #steps: Steps;
  #unheard: (() => void) | null = null;

  constructor(all: All, history: History, half: Half, stores: any) {
    this.all = all;
    this.history = history;
    this.#steps = new Steps(history);
    this.half = half;
    this.stores = stores;
    // (A server shows once: nothing there follows a signal, so these are plain fields there.)
    const { stays } = half;
    this.now = new Signal<Spot>(this.#spot(all.table.reach(history.address), null), stays);
    this.under = new Signal<boolean>(false, stays);
    this.fault = new Signal<Error | null>(null, stays);
    this.before = new Signal<readonly Guard<Move>[]>([], stays);
    this.leaving = new Signal<readonly Leaving[]>([], stays);
    this.after = new Signal<readonly ((move: Move) => void)[]>([], stays);
  }

  #spot(found: Found, before: Spot | null): Spot {
    return new Spot(found, before, this.half.stays);
  }

  /** The first page may be shown: who stands around the pages has been set up, and has said what it asks. True: now. */
  shown(): boolean {
    if (this.isOpen) {
      return true;
    }
    this.#unheard ??= listened(this.history, this);
    const told = this.half.told();
    if (told === "missing") {
      this.now.value = this.#spot(this.all.table.find(this.history.address, true), null);
    } else if (told !== "in" && this.guards(this.now.peek(), null, "start").length > 0) {
      // (Nothing of a page is shown that only might have been let in.)
      void this.#change(this.history.address, "start", false);
      return false;
    }
    this.#show(this.now.peek(), "start", false);
    return true;
  }

  /** `still`: the page stays scrolled as it is. */
  go(address: string, way: Way, still: boolean = false): void {
    if (this.#ended) {
      return;
    }
    if (this.#telling) {
      this.#next = () => this.go(address, way, still);
    } else {
      void this.#change(address, way, false, still);
    }
  }

  /** By so many steps of the history, as its own buttons go. */
  step(by: number): void {
    if (this.#ended) {
      return;
    }
    if (this.#telling) {
      this.#next = () => this.step(by);
    } else {
      if (this.#steps.send(by, true) && this.#steps.goes) {
        // (It tells of it later: what is under way until then has been overtaken all the same.)
        this.#turn += 1;
        this.#drop();
        this.under.value = true;
      }
    }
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
    const move = waits?.move;
    if (!waits || !move) {
      return;
    }
    waits.move = null;
    const { half } = this;
    const show = (): void => {
      // (Another change may have come first: then this one is nobody's.)
      if (waits === this.#waits) {
        this.#over();
        waits.show();
      }
    };
    half.changes(show, move);
  }

  /** What is new stands in its place: `item`, where a level is. */
  tell(item: Item | null = null): void {
    this.#say(item);
    const next = this.#next;
    this.#next = null;
    next?.();
  }

  #say(item: Item | null): void {
    const move = this.#told;
    this.#told = null;
    if (move === null) {
      return;
    }
    this.half.arrives(move, item, this.#still);
    this.#telling = true;
    try {
      for (const run of this.after.peek()) {
        run(move);
      }
    } finally {
      this.#telling = false;
    }
  }

  /** Who began something is gone, or the whole app. */
  giveUp(): void {
    this.#turn += 1;
    this.#drop();
    this.#stay();
  }

  /** The app has ended: it listens to nobody any more, and goes nowhere. */
  end(): void {
    this.#ended = true;
    this.giveUp();
    this.#unheard?.();
    this.#unheard = null;
    this.root = null;
    this.before.value = [];
    this.leaving.value = [];
    this.after.value = [];
  }

  #drop(): void {
    const waits = this.#waits;
    this.#over();
    waits?.end();
  }

  /** Nothing is under way to be shown any more: and nothing holds what was. */
  #over(): void {
    this.#waits = null;
    this.half.changes(null, null);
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
    if (this.#steps.heard(by)) {
      void this.#change(address, by < 0 ? "back" : "forward", true);
    }
    this.#steps.rest();
  }

  /** The history so many steps away from the page that is shown. False: another change came first. */
  async #walk(off: number, turn: number): Promise<boolean> {
    await this.#steps.walk(off, () => turn === this.#turn);
    return turn === this.#turn;
  }

  /** A change comes to nothing: the history goes back to the page that is shown, when it has left it. */
  #stay(): void {
    void this.#walk(0, this.#turn);
    this.#rest();
  }

  /** Whether something isn't saved, whoever says so. */
  get unsaved(): boolean {
    return this.leaving.value.some((l) => l.unsaved());
  }

  /** Who is asked on the way to `to`, in turn. Where only the query is another one, or the `#id`, it isn't the page's own guard. */
  guards(to: Spot, from: Spot | null, way: Way): (() => any)[] {
    const { stores } = this;
    const move: Move = { to: to.place, from: from?.place ?? null, way };
    const enter = ends(from, to) ? to.found.page?.options?.beforeEnter : undefined;
    const all = this.before.peek().map((guard) => (): any => guard(move, stores));
    return enter === undefined ? all : [...all, () => enter(to.at, stores)];
  }

  /** `gone`: the history is there already. */
  async #change(address: string, way: Way, gone: boolean, still: boolean = false): Promise<void> {
    // (First whoever hasn't been told of the page one is at. Where they would go is overtaken by this.)
    this.#say(null);
    this.#next = null;
    this.#drop();
    this.#turn += 1;
    const turn = this.#turn;
    const from = this.isOpen ? this.now.peek() : null;
    const first = this.#spot(this.all.table.reach(address), from);
    if (!gone) {
      // (Steps that the history has still to tell of were asked for before this. After one of them they are the newer ones.)
      this.#steps.overtaken();
    }
    if (from?.place.href === first.place.href) {
      // (Two entries with one address: then it is the page of this one as well.)
      if (gone) {
        this.#steps.shown();
        // (Each was scrolled in its own way all the same.)
        this.half.leaves();
        this.half.arrives({ to: first.place, from: from!.place, way }, null, false);
      }
      this.#stay();
      return;
    }
    this.under.value = true;
    try {
      const asks = from !== null && ends(from, first) && this.unsaved;
      const steps = gone ? this.#steps.off : 0;
      // Who leaves is asked where one is: a browser can't be stopped, only sent back.
      const at = asks ? 0 : steps;
      if (!this.#steps.isAt(at) && !(await this.#walk(at, turn))) {
        return;
      }
      if (asks && !(await this.#mayLeave(turn))) {
        if (turn === this.#turn) {
          this.#rest();
        }
        return;
      }
      if (!this.#steps.isAt(steps) && !(await this.#walk(steps, turn))) {
        return;
      }
      const to =
        this.guards(first, from, way).length > 0 ? await this.asked(first, from, way, turn) : first;
      if (turn !== this.#turn) {
        return;
      }
      this.#begin(to, way, from, still);
    } catch (e) {
      if (turn === this.#turn) {
        this.fault.value = e instanceof Error ? e : new Error(`${e}`);
        this.#stay();
      }
    }
  }

  async #mayLeave(turn: number): Promise<boolean> {
    for (const { unsaved, may } of this.leaving.peek()) {
      if (unsaved()) {
        if ((await may()) !== true || turn !== this.#turn) {
          return false;
        }
      }
    }
    return true;
  }

  /** Where the guards let one go. (When another change came first nobody wants to know.) */
  async asked(first: Spot, from: Spot | null, way: Way, turn: number = this.#turn): Promise<Spot> {
    const { table } = this.all;
    let to = first;
    let last = first;
    for (let sent: number = 0; sent <= MOST; sent++) {
      const answer = await this.#answer(to, from, way, turn);
      if (answer === null || turn !== this.#turn) {
        return to;
      }
      if (answer === "missing") {
        return this.#spot(table.find(to.found.address, true), from);
      }
      last = to;
      to = this.#spot(table.reach(answer.href), from);
      if (to.place.href === from?.place.href) {
        return to;
      }
    }
    throw new Error(
      DEV
        ? `router: guards send on without an end, from "${last.place.href}" to "${to.place.href}"`
        : `router: "${to.place.href}" 11`,
    );
  }

  /** What the first guard says that has something against it. "missing", or a place; null: nobody has. */
  async #answer(to: Spot, from: Spot | null, way: Way, turn: number): Promise<any> {
    for (const asks of this.guards(to, from, way)) {
      const answer: any = await asks();
      if (answer !== null || turn !== this.#turn) {
        return answer;
      }
    }
    return null;
  }

  /** The outermost level that is another one begins what is new. Where nobody shows that level nothing is begun, and it finds its own when it comes. */
  #begin(to: Spot, way: Way, from: Spot | null, still: boolean): void {
    if (from?.place.href === to.place.href) {
      this.#stay();
      return;
    }
    const same = from === null ? 0 : from.common(to);
    const seat =
      same === to.levels.length
        ? null
        : same === 0 ? this.root : this.#items().at(same - 1)?.seat ?? null;
    if (from === null && seat !== null) {
      // Nothing stands there yet that could stay meanwhile.
      this.#show(to, way, still, () => seat.first());
      return;
    }
    const move: Move = { to: to.place, from: from?.place ?? null, way };
    if (seat === null) {
      const show = (): void => {
        this.#show(to, way, still);
        // (Where no level is there that says when the change has been shown.)
        if (this.#items().length < to.levels.length) {
          this.tell();
        }
      };
      this.#waits = { move, show, end: () => {} };
      this.arrived();
      return;
    }
    const item = seat.itemOf(to);
    const begun = seat.begins(this.half.around(item));
    this.#waits = {
      move,
      show: () => this.#show(to, way, still, () => seat.show(item, begun.shown)),
      end: () => {
        seat.waits.value = null;
        begun.end();
      },
    };
    // (Also when it is ready, as an app may show it later: the place may go before that, and then it is given up.)
    seat.waits.value = begun;
    if (untrack(() => begun.ready())) {
      this.arrived();
    }
  }

  /** The address, the place and the levels, in one turn. `put`: what puts those that are new in their place. */
  #show(to: Spot, way: Way, still: boolean, put: () => void = () => {}): void {
    const from = this.isOpen ? this.now.peek() : null;
    if (from !== null) {
      this.half.leaves();
    }
    // (Not the place's own: what the route doesn't know of the query may be for somebody else, who reads it later.)
    const { address } = to.found;
    if (way === "push") {
      this.history.push(address);
    } else if (this.history.address !== address) {
      this.history.replace(address);
    }
    this.isOpen = true;
    this.#steps.shown();
    this.#still = still;
    this.now.value = to;
    for (const at of this.#items()) {
      at.follow(to);
    }
    put();
    this.#told = { to: to.place, from: from?.place ?? null, way };
    this.#rest();
  }

  /** What is shown, the outermost first. */
  #items(): Item[] {
    const all: Item[] = [];
    for (let at = this.root?.item ?? null; at !== null; at = at.seat?.item ?? null) {
      all.push(at);
    }
    return all;
  }
}

function listened(history: History, by: Moves): () => void {
  return history.listen((address, steps) => by.heard(address, steps));
}

/** Whether a level ends on the way from one to the other, or nobody was anywhere yet. */
function ends(from: Spot | null, to: Spot): boolean {
  return from === null || from.common(to) < to.levels.length;
}
