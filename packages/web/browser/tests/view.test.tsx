// web: values seen another way.

import { numberOrNull, numeric, Signal, trimmed, untrack, view } from "velvet/core";
import { component } from "velvet/web/page";
import { same, settled, shown, test } from "./kit";

test("a view reads and writes through, and follows what it is of", async (root) => {
  const all = new Signal([1, 2]);
  const second = view(all, (a) => a[1], (b, old) => [old[0], b]);
  await shown(component(() => () => <p>{second.value}</p>), root);
  second.value = 5;
  await settled();
  same([all.peek(), second.peek(), root.textContent], [[1, 5], 5, "5"]);
});

test("texts and numbers", () => {
  const text = new Signal(""), n = new Signal(1), m = new Signal<number | null>(1);
  trimmed(text).value = "  a b ";
  const say = (s: string) => { numeric(n).value = s; numberOrNull(m).value = s; return [n.peek(), m.peek()]; };
  same(text.peek(), "a b");
  same([say(" 2.5 "), say("0x10"), say(""), say("1e3"), say("1e999"), say("abc")], [[2.5, 2.5], [2.5, 2.5], [2.5, null], [1000, 1000], [1000, 1000], [1000, 1000]]);
  m.value = null;
  same([numberOrNull(m).peek(), numeric(n).peek()], ["", "1000"]);
});

test("an effect that writes through a view doesn't run again for it", async (root) => {
  const n = new Signal(1);
  let runs = 0;
  await shown(component(({ effect }) => {
    effect(() => { runs++; numeric(n).value = "7"; });
    return () => <p>{untrack(() => n.value)}</p>;
  }), root);
  n.value = 3;
  await settled();
  same(runs, 1);
});
