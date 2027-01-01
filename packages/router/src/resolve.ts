// router (internal): the place an address leads to. A `Place` comes only from a route, so what a route doesn't know of an address is left out.

import type { Place } from "./route";
import type { Found } from "./table";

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
