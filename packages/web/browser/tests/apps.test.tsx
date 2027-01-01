// web: several apps on one page, each with its own stores.

import { mount } from "velvet/core";
import { component } from "velvet/web/page";
import { counting, ended, step } from "./counting";
import { press, same, settled, test } from "./kit";

const Shows = component(({ inject }) => {
  const { count, seen } = inject(counting);
  return () => <p>{count.value} {seen.value}<button onClick={() => { count.value += 1; }} /></p>;
});

test("two apps have a store each, and the end of one leaves the other's", async (root) => {
  const [a, b] = [0, 1].map(() => root.appendChild(document.createElement("div")));
  ended.length = 0;
  const Two = component(() => () => <section><Shows /><Shows /></section>);
  const endA = mount(Two, a), endB = mount(Shows, b);
  press(a);
  await settled();
  same([a.textContent, b.textContent], ["1 0>1 by 11 0>1 by 1", "0 "]);
  endA();
  same([ended, a.childNodes.length], [["store"], 0]);
  press(b);
  await settled();
  same(b.textContent, "1 0>1 by 1");
  endB();
  same(ended.length, 2);
});

test("a store sees nothing that a component provides", async (root) => {
  const App = component(({ provide }) => {
    provide(step, 5);
    return () => <Shows />;
  });
  const end = mount(App, root);
  press(root);
  await settled();
  same(root.textContent, "1 0>1 by 1");
  end();
});
