// router (internal): `Spot`, all that one address of the app comes to: its place, and the layouts and the page that show it, level by level.

import { Signal } from "velvet/core";
import type { LayoutLine, PageLine } from "./entry";
import { MOST, placeOf } from "./resolve";
import { Place } from "./route";
import type { Found, Table } from "./table";

/** A layout or a page with the params of its own route: it stands as long as the next address has the same one in the same place. */
export class Level {
  /** Null for a page that nobody has. */
  readonly line: LayoutLine | PageLine | null;
  readonly params: Record<string, string>;
  readonly #said: string;

  constructor(line: LayoutLine | PageLine | null, all: Record<string, string>) {
    const own: Record<string, string> = {};
    for (const { kind, text } of line?.route?.form.parts ?? []) {
      if (kind !== "fixed") {
        own[text] = all[text];
      }
    }
    this.line = line;
    this.params = own;
    this.#said = JSON.stringify(Object.keys(own).map((name) => own[name]));
  }
  isSame(as: Level): boolean {
    return this.line === as.line && this.#said === as.#said;
  }
}

export class Spot {
  readonly place: Place;
  readonly found: Found;
  /** The outermost first; the last one is the page, or what says that nobody has it. */
  readonly levels: readonly Level[];
  /** What the page is given: `{ params, query }`. */
  readonly at: any;
  /** The title that the page has set. One that stays takes it along. */
  readonly title: Signal<string | null>;

  /** `before`: where one is. What stays of it keeps what it was given, so that nobody hears of a change that is none. */
  constructor(place: Place, found: Found, before: Spot | null = null) {
    const { route, params, search, layouts, page } = found;
    const levels: Level[] = [...layouts.map((l) => new Level(l, params)), new Level(page, params)];
    this.place = place;
    this.found = found;
    this.levels = levels;
    const at: any = route === null ? { params, query: {} } : route.said(params, search);
    const stays = before !== null && before.common(this) === levels.length;
    this.at = stays ? { params: before!.at.params, query: at.query } : at;
    this.title = stays ? before!.title : new Signal<string | null>(null);
  }

  /** How many levels are the same in `next`, from the outermost on. */
  common(next: Spot): number {
    const [a, b] = [this.levels, next.levels];
    let n: number = 0;
    while (n < a.length && n < b.length && a[n].isSame(b[n])) {
      n += 1;
    }
    return n;
  }

  /** The title that the table says. */
  get usual(): string {
    const title: any = this.found.page?.options?.title;
    return typeof title === "string"
      ? title
      : typeof title === "function" ? `${title(this.at)}` : "";
  }
}

/** What an address comes to, by way of all that were. An address that nobody has, or that is sent on and on, is a spot too: the one that says so. */
export function spotAt(table: Table, address: string, before: Spot | null): Spot {
  let now = address;
  for (let i: number = 0; i <= MOST; i++) {
    const found = table.find(now);
    if (found.kind === "moved") {
      now = found.to;
      continue;
    }
    return new Spot(placeOf(found) ?? Place.lost(now), found, before);
  }
  return lostAt(table, address, before);
}

/** The same address, as if nobody had it. */
export function lostAt(table: Table, address: string, before: Spot | null): Spot {
  return new Spot(Place.lost(address), table.lost(address), before);
}
