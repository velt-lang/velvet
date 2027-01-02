// `onSleep` and `onWake` of a context: the page isn't seen any more, or is again. A page that is hidden may be ended without another word.

import { later } from "velvet/core/page/cx";
import type { Owner } from "velvet/reactive/page/owner";
/** (A page that is left is hidden first, so one event says it all.) */
export function onSeen(own: Owner, hidden: boolean, f: () => unknown): void {
  const run = later(own, f), turn = () => { if (document.hidden === hidden) run(); };
  document.addEventListener("visibilitychange", turn);
  own.onEnd(() => document.removeEventListener("visibilitychange", turn));
}
