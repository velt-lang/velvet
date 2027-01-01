// web: `ref` on a tag: the element itself while it is there, for what only an element can do, such as taking the focus.

import { hydrate, ref, Signal } from "velvet/core";
import { component } from "velvet/web/page";
import { html, same, settled, shown, test } from "./kit";

test("a ref on a tag has the element while it is there, and nothing before and after", async (root) => {
  const box = ref<HTMLElement>(), there = new Signal(true);
  same(box.current, null);
  const end = await shown(component(() => () => <div>{there.value && <b ref={box}>x</b>}</div>), root);
  same(box.current === root.querySelector("b"), true);
  there.value = false;
  await settled();
  same(box.current, null);
  there.value = true;
  await settled();
  same(box.current === root.querySelector("b"), true);
  end();
  same(box.current, null);
});

test("a ref is there when `onMounted` runs, and its element can take the focus", async (root) => {
  const field = ref<HTMLInputElement>(), text = new Signal("Ada");
  document.body.append(root);
  const end = await shown(component(({ onMounted }) => {
    onMounted(() => field.current!.focus());
    return () => <p><input id="a" /><input id="b" ref={field} model={text} {...{ title: "t" }} /></p>;
  }), root);
  same([document.activeElement?.id, field.current!.value, field.current!.title], ["b", "Ada", "t"]);
  end();
});

test("another ref in a later render takes the element, and the one before lets it go", async (root) => {
  const one = ref<HTMLElement>(), two = ref<HTMLElement>(), which = new Signal<typeof one | undefined>(one);
  const end = await shown(component(() => () => <b ref={which.value}>x</b>), root);
  const b = root.querySelector("b");
  which.value = two;
  await settled();
  same([one.current, two.current === b], [null, true]);
  which.value = undefined;
  await settled();
  same([one.current, two.current, root.querySelector("b") === b, b!.hasAttribute("ref")], [null, null, true, false]);
  end();
});

test("a ref on a page that a server wrote is the server's element", async (root) => {
  const box = ref<HTMLElement>();
  root.innerHTML = "<p><b>x</b></p>";
  const b = root.querySelector("b");
  hydrate(component(() => () => <p><b ref={box}>x</b></p>), root);
  await settled();
  same(box.current === b, true);
});

test("a ref that moves from one tag to another in one render has the other, whichever is told first", async (root) => {
  const box = ref<HTMLElement>(), first = new Signal(true);
  const end = await shown(component(() => () => <p><b ref={first.value ? box : undefined} /><i ref={first.value ? undefined : box} /></p>), root);
  same(box.current?.localName, "b");
  first.value = false;
  await settled();
  same(box.current?.localName, "i");
  first.value = true;
  await settled();
  same(box.current?.localName, "b");
  end();
  same(box.current, null);
});

test("a ref out of a spread isn't taken, and is no attribute", async (root) => {
  const box = ref<HTMLElement>();
  const end = await shown(component(() => () => <b {...{ ref: box, title: "t" }}>x</b>), root);
  same([box.current, html(root)], [null, '<b title="t">x</b>']);
  end();
});
