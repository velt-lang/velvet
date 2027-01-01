// web: who hears of a signal, from run to run. (What signals promise stands in the tests of velvet/reactive/frame, which run on these too.)

import { Computed, Effect, flush, Signal } from "../signal";
import { same, test } from "./kit";

/** How many read `of`. */
function heard(of: Signal<any>): number {
  let n = 0;
  for (let l = (of as any).readers?.first ?? null; l !== null; l = l.next) n++;
  return n;
}

test("a run that reads in another order, more or less hears of just what it read", () => {
  const all = ["a", "b", "c", "d"].map((x) => new Signal(x)), which = new Signal([0, 1, 2]), seen: string[] = [];
  const e = new Effect(() => { seen.push(which.value.map((i) => all[i].value).join("")); });
  for (const next of [[2, 1, 0], [1], [3, 1, 3, 0, 1], [], [0, 1, 2, 3], [0, 3], [2, 0, 3]]) {
    which.value = next;
    flush();
    same(all.map(heard), all.map((_, i) => (next.includes(i) ? 1 : 0)));
  }
  all[1].value = "x";
  flush();
  all[0].value = "y";
  flush();
  same(seen, ["abc", "cba", "b", "dbdab", "", "abcd", "ad", "cad", "cyd"]);
  e.end();
  same([...all, which].map(heard), [0, 0, 0, 0, 0]);
});

test("one that ends in the middle of its run hears of nothing that it reads after", () => {
  const a = new Signal(0), b = new Signal(0);
  let e: Effect | null = null, runs = 0;
  e = new Effect(() => {
    runs++;
    if (a.value === 1) e!.end();
    void b.value;
  });
  a.value = 1;
  flush();
  same([runs, heard(a), heard(b)], [2, 0, 0]);
});

test("a computed value that fails in the middle hears of what it had read, and of nothing else", () => {
  const a = new Signal(1), b = new Signal(1);
  const sum = new Computed(() => {
    if (a.value === 0) throw new Error("nothing");
    return a.value + b.value;
  });
  const e = new Effect(() => { try { void sum.value; } catch { /* (it is asked for what it heard) */ } });
  a.value = 0;
  flush();
  same([heard(a), heard(b)], [1, 0]);
  a.value = 2;
  flush();
  same([sum.peek(), heard(a), heard(b)], [3, 1, 1]);
  e.end();
});
