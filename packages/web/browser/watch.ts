// `watch` of a context.

import type { Context } from "./cx";
import { unread } from "./signal";

type Watch = <T>(source: () => T, run: (now: T, before: T) => void) => void;
declare module "./cx" {
  interface Context {
    readonly watch: Watch;
  }
}
export const watch = ({ effect }: Context): Watch => <T>(source: () => T, run: (now: T, before: T) => void): void => {
  let old: T, first = true;
  effect(() => {
    const now = source();
    if (!first && !Object.is(now, old)) unread(() => run(now, old));
    old = now;
    first = false;
  });
};
