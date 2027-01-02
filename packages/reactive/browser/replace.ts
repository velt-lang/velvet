// `replace`: all of an object that is state at once (velvet/reactive's src/replace.velt says what it promises). In a file of its own: a page
// that doesn't call it has nothing of it in its script.

import { unread } from "./signal";

/** Every field of `state` as in `next`, and none that `next` hasn't. For plain objects and records, whose names can be listed. Who calls it follows nothing by it. */
export function replace<T extends object>(state: T, next: T): void {
  const to = state as Record<string, unknown>, from = next as Record<string, unknown>;
  unread(() => {
    // (One list for both, as the other half has: a name that `from` has and doesn't list goes too.)
    const names = Object.keys(from), stay = new Set(names);
    for (const key of Object.keys(to)) if (!stay.has(key)) delete to[key];
    for (const key of names) to[key] = from[key];
  });
}
