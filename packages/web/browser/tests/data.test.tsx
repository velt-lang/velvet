// web: loads: their states, who asks, what is given up, and what a server sent.

import { type AsyncState, type Child, hydrate, type Signal } from "velvet/core";
import { component } from "velvet/web/page";
import { html, Outside, same, settled, shown, test } from "./kit";

const states = (of: AsyncState<string>): string => `${of.state} ${of.value ?? "-"} ${of.error?.message ?? "-"}`;

test("the five states, with the value and the error of each", async (root) => {
  const outside = new Outside(), said: string[] = [];
  let data!: AsyncState<string>, key!: Signal<string | null>;
  await shown(component(({ signal, useData }) => {
    key = signal<string | null>(null);
    data = useData(() => key.value, outside.ask);
    return () => { said.push(states(data)); return <p />; };
  }), root);
  const step = async (run: () => void) => { run(); await settled(); };
  await step(() => { data.refresh(); });
  await step(() => { key.value = "a"; });
  await step(() => outside.asked[0].answer("A"));
  await step(() => data.refresh());
  await step(() => outside.asked[1].refuse("no"));
  await step(() => data.refresh());
  await step(() => outside.asked[2].answer("B"));
  await step(() => { key.value = null; });
  same(said, ["idle - -", "pending - -", "ready A -", "refreshing A -", "errored A no", "pending A no", "ready B -", "idle - -"]);
});

test("a refresh shows nothing new until the answer is there", async (root) => {
  const outside = new Outside();
  let data!: AsyncState<string>, renders = 0;
  await shown(component(({ useData }) => {
    data = useData("a", outside.ask);
    return () => { renders++; return <p>{data.match({ ready: (v): Child => v })}</p>; };
  }), root);
  outside.asked[0].answer("A");
  await settled();
  const before = renders;
  data.refresh();
  await settled();
  same([renders - before, html(root)], [0, "<p>A</p>"]);
  outside.asked[1].answer("A");
  await settled();
  same(renders - before, 1);
});

test("a question that nobody waits for is aborted: another key, a newer question, the end", async (root) => {
  const outside = new Outside();
  let data!: AsyncState<string>, key!: Signal<string>;
  const end = await shown(component(({ signal, useData }) => {
    key = signal("a");
    data = useData(() => ["k", key.value], outside.ask);
    return () => <p>{states(data)}</p>;
  }), root);
  const gone = () => outside.asked.map((a) => a.signal.aborted);
  key.value = "b";
  await settled();
  same(gone(), [true, false]);
  data.refresh();
  same(gone(), [true, true, false]);
  outside.asked[1].answer("old");
  await settled();
  same(root.textContent, "pending - -");
  outside.asked[2].answer("new");
  await settled();
  same([root.textContent, gone()], ["ready new -", [true, true, false]]);
  data.refresh();
  end();
  same(gone(), [true, true, false, true]);
});

test("a load that throws at once has failed", async (root) => {
  await shown(component(({ useData }) => {
    const data = useData("a", (): Promise<string> => { throw new Error("at once"); });
    return () => <p>{states(data)}</p>;
  }), root);
  same(root.textContent, "errored - at once");
});

/** What a server's scripts write. */
interface Sent { data: Record<string, unknown>; wait?: Record<string, number>; late?: (id: number | string) => void }
const page = (globalThis as unknown as { __ui: Sent }).__ui;

test("what the server loaded isn't asked for again, by none of those that wanted it", async (root) => {
  const outside = new Outside();
  const One = component(({ useData }) => {
    const data = useData(["book", 7], outside.ask);
    return () => <i>{data.match({ ready: (v): Child => v })}</i>;
  });
  page.data['["book",7]'] = "Kindred";
  root.innerHTML = "<p><i>Kindred</i><i>Kindred</i></p>";
  hydrate(component(() => () => <p><One /><One /></p>), root);
  await settled();
  same([outside.asked.length, html(root), Object.keys(page.data)], [0, "<p><i>Kindred</i><i>Kindred</i></p>", []]);
});

test("a key with the name of something that every object has is a key as any other", async (root) => {
  const outside = new Outside();
  await shown(component(({ useData }) => {
    const data = useData("constructor", outside.ask);
    return () => <p>{data.state}</p>;
  }), root);
  same([outside.asked.length, root.textContent], [1, "pending"]);
});

test("late content is taken over with all that is begun in it", async (root) => {
  const outside = new Outside();
  const Page = component(() => () => <b>begun</b>);
  const View = component(({ out }) => {
    const it = out.begins()(<Page />);
    return () => <div>{it}</div>;
  });
  const App = component(({ useData }) => {
    const data = useData("late", outside.ask, { late: true });
    return () => data.match({ pending: () => <i>waits</i>, ready: (v): Child => <section>{v}<View /></section> });
  });
  root.innerHTML = "<!--7--><i>waits</i><!--/7-->";
  page.wait = { late: 1 };
  page.late = () => {
    root.querySelector("i")!.remove();
    root.firstChild!.after(document.createRange().createContextualFragment("<section>here<div><b>begun</b></div></section>"));
  };
  hydrate(App, root);
  await settled();
  page.data.late = "here";
  page.late("7");
  const b = root.querySelector("b");
  await settled();
  same([outside.asked.length, root.querySelectorAll("b").length, root.querySelector("b") === b, root.textContent], [0, 1, true, "herebegun"]);
  delete page.wait;
  delete page.late;
});
