// router (internal): the place an address leads to. A `Place` comes only from a route, so what a route doesn't know of an address is left out.

import type { Place } from "./route";
import type { Found, Table } from "./table";

/** So many lines "that were" may follow each other: more are a ring. */
export const MOST: number = 10;

/** `address`: from this app's root. Null: nobody has it, it isn't one of this app, or it is sent on and on. */
export function placeIn(table: Table, address: string): Place | null {
  let now = address;
  for (let i: number = 0; i <= MOST; i++) {
    const found = table.find(now);
    if (found.kind === "moved") {
      now = found.to;
      continue;
    }
    return placeOf(found);
  }
  return null;
}

/** Null: nobody has it. */
export function placeOf({ route, params, search, hash }: Found): Place | null {
  return route === null ? null : route.place(params, search).at(idOf(hash.slice(1)));
}

/** What is after the "#", decoded: "" for what can't be. */
export function idOf(hash: string): string {
  try {
    return decodeURIComponent(hash);
  } catch {
    return "";
  }
}
