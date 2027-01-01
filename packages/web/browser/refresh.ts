// velvet/web (internal): loads asked again by their keys. Apart from data.ts, so that a page that loads nothing has this and no more of it.

import type { AsyncState } from "./data";

/** Every load of what the page shows, or has begun. */
export const live = new Set<AsyncState<unknown>>();
/** What the texts of all keys begin with that `key` covers, by whole parts; a text alone is the list of it. */
const begins = (key: string): string => `${(/^\[.*\]$/s.test(key) ? key : JSON.stringify([key])).slice(0, -1)},`;

/** The rules: packages/core/src/refresh.velt. */
export function refreshLoads(keys: string[]): void {
  // (A load that has no key asks for nothing.)
  const all = [...live].filter((data) => keys.some((key) => key !== "" && begins(data.key).startsWith(begins(key))));
  for (const data of all) data.spoil();
  for (const data of all) data.again();
}
