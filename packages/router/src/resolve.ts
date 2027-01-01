// router (internal): the place an address leads to. A `Place` comes only from a route, so what a route doesn't know of an address is left out.

import type { Place } from "./route";
import type { Table } from "./table";

/** So many lines "that were" may follow each other: more are a ring. */
const MOST: number = 10;

/** `address`: from this app's root. Null: nobody has it, it isn't one of this app, or it is sent on and on. */
export function placeIn(table: Table, address: string): Place | null {
  let now = address;
  for (let i: number = 0; i <= MOST; i++) {
    const { kind, route, params, search, hash, to } = table.find(now);
    if (kind === "moved") {
      now = to;
      continue;
    }
    if (route === null) {
      return null;
    }
    return route.place(params, search).at(idOf(hash));
  }
  return null;
}

/** "" for one that can't be decoded. */
function idOf(hash: string): string {
  try {
    return decodeURIComponent(hash.slice(1));
  } catch {
    return "";
  }
}
