// web: who hears of a signal. (What signals promise stands in the tests of velvet/reactive/frame, which run on the page's too.)

import { component } from "velvet/web/page";
import { Effect, flush, Signal } from "velvet/reactive/page/signal";
import { html, same, settled, shown, test } from "./kit";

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

test("a computed value that a component in the render has changed is followed after it", async (root) => {
  const items = new Signal(1);
  const Inner = component(() => {
    items.value = 2;
    return () => <i>in</i>;
  });
  const end = await shown(component(({ computed }) => {
    const some = computed(() => items.value > 0);
    return () => <p>{`${some.value}`}<Inner /></p>;
  }), root);
  same(html(root), "<p>true<i>in</i></p>");
  items.value = -1;
  await settled();
  same(html(root), "<p>false<i>in</i></p>");
  end();
});
