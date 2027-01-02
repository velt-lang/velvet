// `watch` of a context.

import type { Context } from "./cx";
import { unread } from "velvet/reactive/page/signal";

type Watch = <T>(source: () => T, run: (now: T, before: T) => void) => void;
export const watch = ({ effect, own }: Context): Watch => <T>(source: () => T, run: (now: T, before: T) => void): void => {
  let first = true, old: T;
  effect(() => {
    const now = source(), before = old;
    old = now;
    if (!first && !Object.is(now, before)) {
      unread(() => run(now, before));
      // (What `run` changed itself it isn't told. But the next change is one from there, and of what `source` reads now.)
      if (own.active) old = source();
    }
    first = false;
  });
};
