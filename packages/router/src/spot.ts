// router (internal): `Spot`, all that one address of the app comes to: its place, and the layouts and the page that show it, level by level.

import { Signal } from "velvet/core";
import type { Line, Said } from "./entry";
import { placeOf } from "./resolve";
import { Place } from "./route";
import type { Found } from "./table";

/** A layout or a page with the params of its own route: it stands as long as the next address has the same one in the same place. */
export class Level {
  /** Null for a page that nobody has. */
  readonly line: Line | null;
  readonly params: Record<string, string>;
  readonly #said: string;

  constructor(line: Line | null, all: Record<string, string>) {
    const own: Record<string, string> = {};
    for (let one = line?.route?.form.parts ?? null; one !== null; one = one.next) {
      const { text, isFixed } = one.it;
      if (!isFixed) {
        own[text] = all[text];
      }
    }
    this.line = line;
    this.params = own;
    this.#said = JSON.stringify(own);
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

  /** `before`: where one is. What stays of it keeps what it was given, so that nobody hears of a change that is none. `followed`: see `Moves`. */
  constructor(found: Found, before: Spot | null, followed: boolean) {
    const { route, params, search, layouts, page } = found;
    const levels: Level[] = [];
    for (let one = layouts; one !== null; one = one.next) {
      levels.push(new Level(one.it, params));
    }
    levels.push(new Level(page, params));
    this.place = placeOf(found) ?? Place.lost(found.address);
    this.found = found;
    this.levels = levels;
    const at: any = route === null ? { params, query: {} } : route.said(params, search);
    const stays = before !== null && before.common(this) === levels.length;
    this.at = stays ? { params: before!.at.params, query: at.query } : at;
    this.title = stays ? before!.title : new Signal<string | null>(null, followed);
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
    const title = this.found.page?.options?.title;
    return title === undefined ? "" : typeof title === "string" ? title : title(this.at);
  }
}

/** What the nearest of these levels says, from the one at `from` outwards: of its line's options what `of` gives. `undefined`: none does. */
export function nearest<T>(
  levels: readonly Level[],
  from: number,
  of: (said: Said) => T | undefined,
): T | undefined {
  for (let i = from; i >= 0; i--) {
    const all = levels[i].line?.options;
    const said = all === undefined ? undefined : of(all);
    if (said !== undefined) {
      return said;
    }
  }
  return undefined;
}
