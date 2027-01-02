// `watch` of a context.

import type { Context } from "./cx";
import { unread } from "./signal";

type Watch = <T>(source: () => T, run: (now: T, before: T) => void) => void;export const watch = ({ effect }: Context): Watch => <T>(source: () => T, run: (now: T, before: T) => void): void => {
  let old: T, first = true;
  effect(() => {
    const now = source();
    // (What `run` changed itself it isn't told. But the next change is one from there.)
    old = first || Object.is(now, old) ? now : unread(() => (run(now, old), source()));
    first = false;
  });
};
