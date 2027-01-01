// web: loads: their states, who asks, what is given up, and what a server sent.

import { type AsyncState, type Child, type Context, hydrate, type Signal } from "velvet/core";
import { component } from "velvet/web/page";
import { html, Outside, press, same, settled, shown, test } from "./kit";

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
interface Sent { data: Record<string, { v?: unknown; s?: unknown }>; wait?: Record<string, number>; late?: (id: number | string) => void }
const page = (globalThis as unknown as { __ui: Sent }).__ui;

test("what the server loaded isn't asked for again, by none of those that wanted it", async (root) => {
  const outside = new Outside();
  const One = component(({ useData }) => {
    const data = useData(["book", 7], outside.ask);
    return () => <i>{data.match({ ready: (v): Child => v })}</i>;
  });
  page.data['["book",7]'] = { v: "Kindred" };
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

/** A page of which the server still writes, and how it says that it is through. */
function writing(): () => void {
  Object.defineProperty(document, "readyState", { value: "loading", configurable: true });
  return () => {
    delete (document as unknown as { readyState?: string }).readyState;
    document.dispatchEvent(new Event("DOMContentLoaded"));
  };
}
/** A list of loads, each shown by its state and its value. */
const Waits = component<{ keys: string[]; outside: Outside; seen: AsyncState<string>[] }>(({ props, useData }) => {
  const all = props.keys.map((key) => useData(key, props.outside.ask, { late: true }));
  props.seen.push(...all);
  return () => <p>{all.map((a) => `${a.state} ${a.value ?? "-"}`).join(", ")}</p>;
});

test("a load whose answer never came asks for itself once the page is read to its end", async (root) => {
  const outside = new Outside(), through = writing();
  page.wait = { a: 1, b: 1 };
  page.late = () => {};
  root.innerHTML = "<p>pending -, pending -</p>";
  hydrate(component(() => () => <Waits keys={["a", "b"]} outside={outside} seen={[]} />), root);
  page.data.a = { v: "A" };
  page.late("");
  await settled();
  same([root.textContent, outside.asked.length], ["ready A, pending -", 0]);
  through();
  await settled();
  same(outside.asked.length, 1);
  outside.asked[0].answer("B");
  await settled();
  same(root.textContent, "ready A, ready B");
  // And nobody waits for the server from now on.
  await shown(component(() => () => <Waits keys={["b"]} outside={outside} seen={[]} />), root.appendChild(document.createElement("div")));
  same(outside.asked.length, 2);
  delete page.wait;
  delete page.late;
});

test("an answer that is asked for anew before the server's came isn't kept for later", async (root) => {
  const outside = new Outside(), through = writing(), seen: AsyncState<string>[] = [];
  page.wait = { a: 1 };
  page.late = () => {};
  root.innerHTML = "<p>pending -</p>";
  hydrate(component(() => () => <Waits keys={["a"]} outside={outside} seen={seen} />), root);
  seen[0].refresh();
  page.data.a = { v: "old" };
  page.late("");
  same([outside.asked.length, Object.keys(page.data)], [1, []]);
  through();
  delete page.wait;
  delete page.late;
});

test("after the end a refresh asks nothing", async (root) => {
  const outside = new Outside(), seen: AsyncState<string>[] = [];
  const end = await shown(component(() => () => <Waits keys={["a"]} outside={outside} seen={seen} />), root);
  end();
  seen[0].refresh();
  same(outside.asked.length, 1);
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
  const through = writing();
  hydrate(App, root);
  await settled();
  page.data.late = { v: "here" };
  page.late("7");
  const b = root.querySelector("b");
  await settled();
  through();
  same([outside.asked.length, root.querySelectorAll("b").length, root.querySelector("b") === b, root.textContent], [0, 1, true, "herebegun"]);
  delete page.wait;
  delete page.late;
});

test("what the server loaded is for both that want it what it was there", async (root) => {
  interface Seen { at: Date; by: Set<string>; on: Map<string, Date>; note?: string | undefined }
  const got: Seen[] = [];
  const One = component(({ useData }) => {
    const data = useData("seen", (): Promise<Seen> => Promise.reject(new Error("asked")));
    return () => <i>{data.match({ ready: (v): Child => { got.push(v); return [...v.by].join(); } })}</i>;
  });
  page.data.seen = { v: { at: "1970-01-01T00:00:00.005Z", by: ["a", "b"], on: [["x", "1970-01-01T00:00:00.006Z"]], note: null }, s: [["o", "at", "d", "by", ["s", 0], "on", ["m", 0, "d"], "note", ["u", 0]]] };
  root.innerHTML = "<p><i>a,b</i><i>a,b</i></p>";
  hydrate(component(() => () => <p><One /><One /></p>), root);
  await settled();
  same(html(root), "<p><i>a,b</i><i>a,b</i></p>");
  same(got.map((v) => [v.at.getTime(), v.by.has("b"), v.on.get("x")?.getTime(), v.note === undefined]), [[5, true, 6, true], [5, true, 6, true]]);
});

for (const whole of [false, true]) test(`late content beside a load that is there, the context ${whole ? "whole" : "taken apart"}`, async (root) => {
  const outside = new Outside();
  let clicks = 0;
  const body = (ask: Context<{}>["useData"]) => {
    const late = ask("late", outside.ask, { late: true }), there = ask("there", outside.ask);
    return () => late.match({ pending: () => <i>waits</i>, ready: (v): Child => <button onClick={() => { clicks++; }}>{v}{there.value}</button> });
  };
  const App = whole ? component((cx) => body((key, load, options) => cx.useData(key, load, options))) : component(({ useData }) => body(useData));
  root.innerHTML = "<!--7--><i>waits</i><!--/7-->";
  page.data.there = { v: "T" };
  page.wait = { late: 1 };
  page.late = () => {
    root.querySelector("i")!.remove();
    root.firstChild!.after(document.createRange().createContextualFragment("<button>LT</button>"));
  };
  const through = writing();
  hydrate(App, root);
  await settled();
  page.data.late = { v: "L" };
  page.late("7");
  await settled();
  through();
  press(root);
  same([clicks, root.querySelectorAll("button").length, root.textContent, outside.asked.length], [1, 1, "LT", 0]);
  delete page.wait;
  delete page.late;
});
