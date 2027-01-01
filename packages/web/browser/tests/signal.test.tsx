// web: who hears of a signal. (What signals promise stands in the tests of velvet/reactive/frame, which run on the page's too.)

import { Effect, flush, Signal } from "velvet/reactive/page/signal";
import { same, test } from "./kit";

test("an effect that ends in the middle of its run hears of nothing that it reads after", () => {
  const a = new Signal(0), b = new Signal(0), heard = (of: any): number => of.readers?.size ?? 0;
  let e: Effect | null = null, runs = 0;
  e = new Effect(() => {
    runs++;
    if (a.value === 1) e!.end();
    void b.value;
  });
  same([heard(a), heard(b)], [1, 1]);
  a.value = 1;
  flush();
  same([runs, heard(a), heard(b)], [2, 0, 0]);
});
