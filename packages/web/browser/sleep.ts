// `onSleep` and `onWake` of a context: the page isn't seen any more, or is again. A page that is hidden may be ended without another word.

import { later, type Context } from "./cx";

type Moment = (run: () => unknown) => void;
declare module "./cx" {
  interface Context {
    readonly onSleep: Moment;
    readonly onWake: Moment;
  }
}

/** (A page that is left is hidden first, so one event says it all.) */
const seen = ({ own }: Context, hidden: boolean): Moment => (f) => {
  const run = later(own, f), turn = () => { if (document.hidden === hidden) run(); };
  document.addEventListener("visibilitychange", turn);
  own.onEnd(() => document.removeEventListener("visibilitychange", turn));
};
export const onSleep = (cx: Context): Moment => seen(cx, true);
export const onWake = (cx: Context): Moment => seen(cx, false);
