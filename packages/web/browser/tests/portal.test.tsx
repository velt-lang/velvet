// web: `Portal`: content whose place in the page is elsewhere, and which lives and ends with the place where it is written.

import { type Begun, hydrate, Portal, Signal } from "velvet/core";
import { component, mount } from "velvet/web/page";
import { html, press, same, settled, shown, test, unheard } from "./kit";

/** Somewhere else in the page, for one test. */
function elsewhere(id: string): HTMLElement {
  const e = document.createElement("div");
  e.id = id;
  document.body.append(e);
  return e;
}

test("what is in a portal stands in the place that it names, follows what it reads, and goes with it", async (root) => {
  const layer = elsewhere("layer"), n = new Signal(1), there = new Signal(true);
  layer.innerHTML = "<i>was there</i>";
  let ended = 0;
  const Inner = component(({ onUnmounted }) => {
    onUnmounted(() => { ended++; });
    return () => <b>{n.value}</b>;
  });
  const end = await shown(component(() => () => (
    <p>before{there.value && <Portal to="#layer"><Inner /><button onClick={() => { n.value += 1; }}>more</button></Portal>}after</p>
  )), root);
  same([html(root), html(layer)], ["<p>beforeafter</p>", "<i>was there</i><b>1</b><button>more</button>"]);
  press(layer);
  await settled();
  same(html(layer), "<i>was there</i><b>2</b><button>more</button>");
  there.value = false;
  await settled();
  same([html(root), html(layer), ended], ["<p>beforeafter</p>", "<i>was there</i>", 1]);
  there.value = true;
  await settled();
  same(html(layer), "<i>was there</i><b>2</b><button>more</button>");
  end();
  same([html(layer), ended], ["<i>was there</i>", 2]);
  layer.remove();
});

test("a portal without a place goes to the end of the body", async (root) => {
  const end = await shown(component(() => () => <p><Portal><u id="over">over all</u></Portal></p>), root);
  same([document.body.lastElementChild?.id, html(root)], ["over", "<p></p>"]);
  end();
  same(document.getElementById("over"), null);
});

test("a place that the same render brings is found when the page has it", async (root) => {
  document.body.append(root);
  const text = new Signal("a");
  // (One that is written in the tag's own block is there already; one that a value brings comes after the portal.)
  const end = await shown(component(() => () => <main><Portal to="#late">{text.value}</Portal>{text.value !== "" && <div id="late"></div>}</main>), root);
  same(html(root), '<main><div id="late">a</div></main>');
  text.value = "b";
  await settled();
  same(html(root), '<main><div id="late">b</div></main>');
  end();
});

test("a portal that ends before its place was found has never stood anywhere", async (root) => {
  const late = elsewhere("late2"), { parentNode } = late;
  late.remove();
  const end = mount(component(() => () => <main><Portal to="#late2"><b>x</b></Portal></main>), root);
  end();
  parentNode!.append(late);
  await settled();
  same(html(late), "");
  late.remove();
});

test("another place in a later render: the content is made anew there", async (root) => {
  const one = elsewhere("one"), two = elsewhere("two"), to = new Signal("#one");
  const end = await shown(component(() => () => <p><Portal to={to.value}><b>x</b></Portal></p>), root);
  to.value = "#two";
  await settled();
  same([html(one), html(two)], ["", "<b>x</b>"]);
  end();
  same(html(two), "");
  one.remove();
  two.remove();
});

test("an error in a portal goes to the error scope around the place where it is written", async (root) => {
  const layer = elsewhere("failing");
  const Bad = component(() => { throw new Error("no"); });
  const end = await shown(component(({ errorScope }) => {
    errorScope({ fallback: (e) => <i>{e.message}</i> });
    return () => <p><Portal to="#failing"><Bad /></Portal></p>;
  }), root);
  same([html(root), html(layer), unheard.length], ["<i>no</i>", "", 0]);
  end();
  layer.remove();
});

test("and so does one that fails when its place is found later", async (root) => {
  document.body.append(root);
  const Bad = component(() => { throw new Error("late no"); });
  const end = await shown(component(({ errorScope }) => {
    errorScope({ fallback: (e) => <i>{e.message}</i> });
    return () => <p><Portal to="#failing-late"><Bad /></Portal>{[<u id="failing-late" key="u"></u>]}</p>;
  }), root);
  same([html(root), unheard.length], ["<i>late no</i>", 0]);
  end();
});

test("a server writes nothing for a portal: on its page the content is made, and nothing is mended", async (root) => {
  const layer = elsewhere("served");
  root.innerHTML = "<p>beforeafter</p>";
  const p = root.querySelector("p");
  hydrate(component(() => () => <p>before<Portal to="#served"><b>x</b></Portal>after</p>), root);
  await settled();
  same([root.querySelector("p") === p, html(root), html(layer), unheard.length], [true, "<p>beforeafter</p>", "<b>x</b>", 0]);
  layer.remove();
});

test("a portal in what is begun before it is shown has its content when that is shown, with or without a place of its own", async (root) => {
  document.body.append(root);
  const show = new Signal(false);
  const Page = component(() => () => <main><Portal><u id="begun-over">over</u></Portal><Portal to="#begun-late">late</Portal><div id="begun-late"></div></main>);
  const end = await shown(component(({ out }) => {
    const it = out.begins()(<Page />);
    return () => <section>{show.value && it}</section>;
  }), root);
  same([document.getElementById("begun-over"), html(root)], [null, "<section></section>"]);
  show.value = true;
  await settled();
  same([document.body.lastElementChild?.id, html(root)], ["begun-over", '<section><main><div id="begun-late">late</div></main></section>']);
  end();
  same(document.getElementById("begun-over"), null);
});

test("and never stands anywhere when what was begun is given up unseen", async (root) => {
  let it!: Begun;
  const end = await shown(component(({ out }) => {
    it = out.begins()(<p><Portal><u id="given-up">over</u></Portal></p>);
    return () => <section></section>;
  }), root);
  same(document.getElementById("given-up"), null);
  it.end();
  await settled();
  same(document.getElementById("given-up"), null);
  end();
});
