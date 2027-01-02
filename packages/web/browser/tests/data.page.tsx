// web: loads: their states, who asks, what is given up, and what a server sent.

import { type AsyncState, type Begun, type Child, type Context, hydrate, mount, refreshLoads, type Signal } from "velvet/core";
import { component } from "velvet/web/page";
import { live } from "velvet/core/page/refresh";
import { start } from "../lib";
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

test("with `keepPrevious` what was found stays when the key is another one, until the newest answer is there", async (root) => {
  const outside = new Outside(), said: string[] = [];
  let key!: Signal<string | null>, data!: AsyncState<string>;
  await shown(component(({ signal, useData }) => {
    key = signal<string | null>("a");
    data = useData(() => key.value, outside.ask, { keepPrevious: true });
    return () => {
      said.push(states(data));
      return <p>{data.match({ pending: (): Child => "waits", error: (e): Child => e.message, ready: (v): Child => v })}</p>;
    };
  }), root);
  const step = async (run: () => void) => { run(); await settled(); return html(root); };
  same(await step(() => outside.asked[0].answer("A")), "<p>A</p>");
  const p = root.querySelector("p");
  same([await step(() => { key.value = "b"; }), said.at(-1)], ["<p>A</p>", "refreshing A -"]);
  same([await step(() => { key.value = "c"; }), outside.asked.map((a) => a.signal.aborted)], ["<p>A</p>", [false, true, false]]);
  same(await step(() => outside.asked[1].answer("B")), "<p>A</p>");
  same([await step(() => outside.asked[2].answer("C")), said.at(-1), root.querySelector("p") === p], ["<p>C</p>", "ready C -", true]);
  await step(() => { key.value = "d"; });
  // (What was found is another key's: beside the error it would pass for this one's.)
  same([await step(() => outside.asked[3].refuse("no")), said.at(-1)], ["<p>no</p>", "errored - no"]);
  // After an error there is nothing to keep, nor without a key.
  same(await step(() => { key.value = "e"; }), "<p>waits</p>");
  await step(() => outside.asked[4].answer("E"));
  // This key's own value stays when it is asked once more in vain.
  await step(() => data.refresh());
  await step(() => outside.asked[5].refuse("gone"));
  same(said.at(-1), "errored E gone");
  // (Found again: after an error nothing would be kept in any case.)
  await step(() => data.refresh());
  await step(() => outside.asked[6].answer("E"));
  same([await step(() => { key.value = null; }), said.at(-1)], ["<p>waits</p>", "idle - -"]);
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
  page.wait = { a: 1, b: 1, c: 1 };
  page.late = () => {};
  root.innerHTML = "<p>pending -, pending -</p>";
  hydrate(component(() => () => <Waits keys={["a", "b"]} outside={outside} seen={[]} />), root);
  page.data.a = "A";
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
  await shown(component(() => () => <Waits keys={["c"]} outside={outside} seen={[]} />), root.appendChild(document.createElement("div")));
  same(outside.asked.length, 2);
  delete page.wait;
  delete page.late;
});

test("with `keepPrevious` what was found is asked for anew while the server still sends the next, and a switch away from it goes on", async (root) => {
  const outside = new Outside(), through = writing();
  let data!: AsyncState<string>, key!: Signal<string>;
  page.wait = { b: 1, c: 1 };
  page.late = () => {};
  await shown(component(({ signal, useData }) => {
    key = signal("a");
    data = useData(() => key.value, outside.ask, { keepPrevious: true });
    return () => <p>{states(data)}</p>;
  }), root);
  const now = async () => { await settled(); return [root.textContent, (data as unknown as { there: boolean }).there, outside.asked.length]; };
  outside.asked[0].answer("A");
  same(await now(), ["ready A -", true, 1]);
  key.value = "b";
  same(await now(), ["refreshing A -", false, 1]);
  page.data.b = "B";
  page.late("");
  same(await now(), ["ready B -", true, 1]);
  key.value = "c";
  same(await now(), ["refreshing B -", false, 1]);
  // Away before it is there: the server's answer is nobody's.
  key.value = "d";
  same(await now(), ["refreshing B -", false, 2]);
  page.data.c = "C";
  page.late("");
  same(await now(), ["refreshing B -", false, 2]);
  outside.asked[1].answer("D");
  same(await now(), ["ready D -", true, 2]);
  through();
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
  page.data.a = "old";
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

test("late content is shown with all that is begun in it", async (root) => {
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
  page.data.late = "here";
  page.late("7");
  const b = root.querySelector("b");
  await settled();
  through();
  same([outside.asked.length, root.querySelectorAll("b").length, root.querySelector("b") === b, root.textContent], [0, 1, true, "herebegun"]);
  delete page.wait;
  delete page.late;
});

test("what is begun and shown at once is taken over from the server's page", async (root) => {
  const Page = component(() => () => <b>begun</b>);
  const View = component(({ out }) => {
    const it = out.begins()(<Page />);
    return () => <div>{it}</div>;
  });
  root.innerHTML = "<div><b>begun</b></div>";
  const b = root.querySelector("b");
  hydrate(View, root);
  await settled();
  same([root.querySelector("b") === b, html(root)], [true, "<div><b>begun</b></div>"]);
});

test("an app that hydrates another in its setup is taken over to its end", async (root) => {
  const other = document.createElement("div");
  other.innerHTML = "<i>other</i>";
  const Hydrates = component(() => { hydrate(component(() => () => <i>other</i>), other); return () => <u>hydrates</u>; });
  const Begins = component(({ out }) => { const it = out.begins()(<b>begun</b>); return () => <div>{it}</div>; });
  root.innerHTML = "<section><u>hydrates</u><div><b>begun</b></div></section>";
  const b = root.querySelector("b");
  hydrate(component(() => () => <section><Hydrates /><Begins /></section>), root);
  await settled();
  same([root.querySelector("b") === b, root.textContent], [true, "hydratesbegun"]);
});

test("an app that is started in an empty place during a takeover isn't one that a server wrote", async (root) => {
  const outside = new Outside(), other = document.createElement("div");
  let it!: Begun;
  const Needs = component(({ useData }) => { const data = useData("own", outside.ask); return () => <b>{data.state}</b>; });
  const Begins = component(({ out }) => { it = out.begins()(<Needs />); return () => it.ready && it; });
  const Mounts = component(() => { mount(Begins, other); return () => <u>mounts</u>; });
  root.innerHTML = "<u>mounts</u>";
  hydrate(Mounts, root);
  await settled();
  same([it.ready, other.textContent, outside.asked.length], [false, "", 1]);
});

test("what is begun waits for no load of a component that has failed in it, or gone", async (root) => {
  const outside = new Outside();
  const Two = component<{ of: string }>(({ props, useData }) => {
    const first = useData(`${props.of}-first`, outside.ask), second = useData(`${props.of}-second`, outside.ask);
    return () => <p>{first.match({ ready: (v): Child => { throw new Error(v); } })}{second.state}</p>;
  });
  const Holds = component(({ errorScope }) => {
    errorScope({ fallback: (e) => <em>{e.message}</em> });
    return () => <Two of="a" />;
  });
  const Goes = component(({ signal, useData }) => {
    const on = signal(true), data = useData("third", async (signal) => {
      const answer = await outside.ask(signal);
      on.value = false;
      return answer;
    });
    return () => <i>{on.value && <Two of="b" />}{data.value}</i>;
  });
  const begun: Begun[] = [];
  await shown(component(({ out, signal }) => {
    const begins = out.begins(), now = signal(false);
    begun.push(begins(<Holds />), begins(<Goes />));
    return () => <div><button onClick={() => { now.value = true; }} />{now.value && begun}</div>;
  }), root);
  await settled();
  // Two's two in Holds, then Goes's own and Two's two in it.
  same([begun.map((b) => b.ready), outside.asked.length], [[false, false], 5]);
  outside.asked[0].answer("no");
  outside.asked[2].answer("there");
  await settled();
  same([begun.map((b) => b.ready), outside.asked.map((a) => a.signal.aborted)], [[true, true], [false, true, false, true, true]]);
  press(root);
  await settled();
  same(root.querySelector("div")!.textContent, "nothere");
});

test("what is given up before its data is there doesn't become ready by that", async (root) => {
  const outside = new Outside();
  const One = component(({ useData }) => {
    const data = useData("a", outside.ask);
    return () => <p>{data.state}</p>;
  });
  const begun: Begun[] = [], seen: boolean[] = [];
  await shown(component(({ out, effect }) => {
    begun.push(out.begins()(<One />));
    effect(() => { seen.push(begun[0].ready); });
    return () => <div />;
  }), root);
  begun[0].end();
  await settled();
  same([begun[0].ready, seen, outside.asked[0].signal.aborted], [false, [false], true]);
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
  page.data.there = "T";
  page.wait = { late: 1 };
  page.late = () => {
    root.querySelector("i")!.remove();
    root.firstChild!.after(document.createRange().createContextualFragment("<button>LT</button>"));
  };
  const through = writing();
  hydrate(App, root);
  await settled();
  page.data.late = "L";
  page.late("7");
  await settled();
  through();
  press(root);
  same([clicks, root.querySelectorAll("button").length, root.textContent, outside.asked.length], [1, 1, "LT", 0]);
  delete page.wait;
  delete page.late;
});

test("refreshLoads: whole parts of a key cover a load, and nothing is kept of one that went", async (root) => {
  // (The same cases as packages/core/tests/refresh.test.velt.)
  const loads: (string | (string | number | boolean | null)[] | null)[] = ["books", ["books"], ["books", 7], ["books", 7, null], ["books", 71], ["books", "7"], "bookshop", ["new", "books"], 'a","b', ['a","b', 1], ["", 1], "", null];
  let asked: number[] = [];
  const before = live.size;
  const end = await shown(component(({ useData }) => {
    loads.forEach((key, i) => useData(key, async () => { asked.push(i); return ""; }));
    return () => null;
  }), root);
  const covered = (...keys: string[]): number[] => {
    asked = [];
    refreshLoads(keys);
    return asked;
  };
  const json = JSON.stringify;
  same([covered("books"), covered(json(["books"]))], [[0, 1, 2, 3, 4, 5], [0, 1, 2, 3, 4, 5]]);
  same([covered(json(["books", 7])), covered("book"), covered('a","b'), covered(json(["a", "b"]))], [[2, 3], [], [8, 9], []]);
  same([covered(""), covered(), covered("bookshop", "books", json(["books", 7]))], [[], [], [0, 1, 2, 3, 4, 5, 6]]);
  same(live.size - before, loads.length);
  end();
  same([live.size - before, covered("books")], [0, []]);
});

test("refreshLoads: what the server still loads is asked for here, and its answer counts no more", async (root) => {
  const outside = new Outside(), through = writing();
  page.wait = { a: 1, b: 1 };
  page.late = () => {};
  root.innerHTML = "<p>pending -, pending -</p>";
  hydrate(component(() => () => <Waits keys={["a", "b"]} outside={outside} seen={[]} />), root);
  refreshLoads(["a"]);
  same(outside.asked.length, 1);
  outside.asked[0].answer("new");
  await settled();
  page.data.a = "old";
  page.data.b = "B";
  page.late("");
  await settled();
  same([root.textContent, outside.asked.length, Object.keys(page.data)], ["ready new, ready B", 1, []]);
  through();
  delete page.wait;
  delete page.late;
});

test("refreshLoads: what is begun isn't ready while a load in it that had its answer is asked for anew", async (root) => {
  const first = new Outside(), second = new Outside();
  const Two = component(({ useData }) => {
    const one = useData("one", first.ask), two = useData("two", second.ask);
    return () => <p>{one.value} {two.value}</p>;
  });
  let it!: Begun;
  const end = await shown(component(({ out }) => { it = out.begins()(<Two />); return () => it.ready && it; }), root);
  first.asked[0].answer("old");
  await settled();
  refreshLoads(["one"]);
  second.asked[0].answer("2");
  await settled();
  same([it.ready, html(root)], [false, ""]);
  first.asked[1].answer("new");
  await settled();
  same([it.ready, html(root)], [true, "<p>new 2</p>"]);
  end();
});

test("late content is made from the values that came with it: once for two of one key, and the server's own goes", async (root) => {
  const outside = new Outside(), through = writing();
  const Inner = component(({ useData }) => { const data = useData("inner", outside.ask); return () => <i>{data.value}</i>; });
  const App = component(({ useData }) => {
    const data = useData("late", outside.ask, { late: true });
    return () => <p>{data.match({ pending: () => "waits", ready: (v): Child => <b>{v}<Inner /><Inner /></b> })}</p>;
  });
  root.innerHTML = "<!--7--><p>waits</p><!--/7-->";
  // (The app's own, with an id and a name of its choice.)
  const theirs = document.body.appendChild(document.createElement("form"));
  theirs.id = "ui7";
  theirs.name = "currentScript";
  const kept = document.body.appendChild(document.createElement("template"));
  // As the server sends it: the template, and right behind it the script that says it is there; a part whose place is gone has the script alone.
  // (`between`: what something else put into the page before the script came.)
  const between = document.createElement("div");
  const says = (id: string): HTMLTemplateElement => {
    const wrote = document.createElement("template"), script = document.createElement("script");
    script.text = `__ui.late(${JSON.stringify(id)})`;
    document.body.append(...(id === "" ? [script] : [wrote, between, script]));
    script.remove();
    return wrote;
  };
  page.wait = { late: 1 };
  page.late = () => {};
  hydrate(App, root);
  Object.assign(page.data, { late: "here", inner: "in" });
  const wrote = says("7");
  // At once: what the next script of the server brings finds its places.
  same([html(root), wrote.isConnected, between.isConnected], ["<!--7--><p><b>here<i>in</i><i>in</i></b></p><!--/7-->", false, true]);
  says("");
  // (Nor does a call that no script of the page makes take anything.)
  page.late("7");
  same([theirs.isConnected, between.isConnected, kept.isConnected], [true, true, true]);
  theirs.remove();
  kept.remove();
  between.remove();
  await settled();
  same([outside.asked.length, Object.keys(page.data)], [0, []]);
  through();
  delete page.wait;
  delete page.late;
});

test("late data that failed on the server is for the scope around it, which hears of it once", async (root) => {
  const outside = new Outside(), through = writing(), heard: string[] = [], sent = page as Sent & { failed?: Record<string, string> };
  const Needs = component(({ useData }) => {
    const data = useData("late", outside.ask, { late: true });
    return () => <p>{data.match({ pending: () => "waits", ready: (v): Child => v })}</p>;
  });
  const Scope = component(({ errorScope }) => {
    errorScope({ fallback: (e) => <em>{e.message}</em>, onError: (e) => heard.push(e.message) });
    return () => <Needs />;
  });
  root.innerHTML = "<div><!--e3--><!--7--><p>waits</p><!--/7--><!--/e3--><u>after</u></div>";
  const after = root.querySelector("u");
  sent.wait = { late: 1 };
  sent.late = () => {};
  hydrate(component(() => () => <div><Scope /><u>after</u></div>), root);
  same([heard, root.querySelector("u") === after], [[], true]);
  sent.failed = { late: "no books" };
  sent.late("e3");
  await settled();
  same([heard, root.textContent, root.querySelector("em")?.textContent, outside.asked.length], [["no books"], "no booksafter", "no books", 0]);
  through();
  delete sent.failed;
  delete sent.wait;
  delete sent.late;
});

test("a field beside late data keeps what is typed, the focus and the caret when the data comes", async (root) => {
  const outside = new Outside(), through = writing();
  let text!: Signal<string>;
  const Search = component(({ signal, useData }) => {
    text = signal("");
    const data = useData("late", outside.ask, { late: true });
    useData(null, outside.ask);
    return () => <section><input model={text} /><b>{data.value ?? "waits"}</b></section>;
  });
  root.innerHTML = '<!--7--><section><input value=""><b>waits</b></section><!--/7-->';
  page.wait = { late: 1 };
  // (As the server's own script does it, for a page whose script isn't there.)
  page.late = () => { root.querySelector("section")!.outerHTML = '<section><input value=""><b>here</b></section>'; };
  hydrate(Search, root);
  await settled();
  const input = root.querySelector("input")!;
  input.focus();
  input.value = "Kindred";
  input.dispatchEvent(new Event("input"));
  input.setSelectionRange(2, 4);
  page.data.late = "here";
  page.late("7");
  await settled();
  const now = root.querySelector("input")!;
  same([now === input, now.value, text.peek(), document.activeElement === now, now.selectionStart, now.selectionEnd, root.textContent], [true, "Kindred", "Kindred", true, 2, 4, "here"]);
  through();
  delete page.wait;
  delete page.late;
});

/** One load, shown by its state and its value. `seen` gets it. */
const Asks = component<{ of: string; as: string; outside: Outside; seen: Record<string, AsyncState<string>> }>(({ props, useData }) => {
  const data = (props.seen[props.as] = useData(() => props.of, props.outside.ask));
  return () => <p>{data.state} {data.value ?? "-"} {data.error?.message ?? "-"};</p>;
});
const aborted = (of: Outside): boolean[] => of.asked.map((a) => a.signal.aborted);

test("one question for a key: who comes waits with the others, and the last who goes ends it", async (root) => {
  const first = new Outside(), others = new Outside(), seen: Record<string, AsyncState<string>> = {};
  let now!: Signal<string[]>, key!: Signal<string>;
  const end = await shown(component(({ signal }) => {
    now = signal(["a", "b"]);
    key = signal("k");
    return () => now.value.map((as) => <Asks key={as} as={as} of={as === "b" ? key.value : "k"} outside={as === "a" ? first : others} seen={seen} />);
  }), root);
  now.value = ["a", "b", "c"];
  await settled();
  same([first.asked.length, others.asked.length], [1, 0]);
  // Who began it goes: it is the others' question still.
  now.value = ["b", "c"];
  await settled();
  same(aborted(first), [false]);
  key.value = "other";
  await settled();
  same([aborted(first), others.asked.length], [[false], 1]);
  first.asked[0].answer("K");
  await settled();
  same(root.textContent, "pending - -;ready K -;");
  // Nothing is kept for who comes afterwards.
  key.value = "k";
  await settled();
  same([aborted(others), root.textContent], [[true, false], "pending - -;ready K -;"]);
  now.value = [];
  await settled();
  same(aborted(others), [true, true]);
  // What was ended so is for nobody new.
  now.value = ["a"];
  await settled();
  same([first.asked.length, first.asked[1].signal.aborted], [2, false]);
  end();
});

test("a refresh puts another question in the place of the one that is asked, for all who wait, and a failure is for all", async (root) => {
  const outside = new Outside(), seen: Record<string, AsyncState<string>> = {};
  let now!: Signal<string[]>;
  const end = await shown(component(({ signal }) => {
    now = signal(["a", "b"]);
    return () => now.value.map((as) => <Asks key={as} as={as} of="k" outside={outside} seen={seen} />);
  }), root);
  outside.asked[0].answer("1");
  await settled();
  now.value = ["a", "b", "c"];
  await settled();
  // `a` and `c` wait, `b` keeps what it has.
  seen.a.refresh();
  outside.asked[1].answer("old");
  await settled();
  same([aborted(outside), root.textContent], [[false, true, false], "refreshing 1 -;ready 1 -;pending - -;"]);
  outside.asked[2].refuse("no");
  await settled();
  same(root.textContent, "errored 1 no;ready 1 -;errored - no;");
  refreshLoads(["k"]);
  await settled();
  same([outside.asked.length, root.textContent], [4, "pending 1 no;refreshing 1 -;pending - no;"]);
  // Also when one of them asks already: its answer may be from before.
  refreshLoads(["k"]);
  same([outside.asked.length, aborted(outside)[3]], [5, true]);
  outside.asked[4].answer("2");
  await settled();
  same(root.textContent, "ready 2 -;ready 2 -;ready 2 -;");
  end();
});

test("what two wait for from the server is asked for once, for both, when one of them wants it anew", async (root) => {
  const outside = new Outside(), through = writing(), seen: AsyncState<string>[] = [];
  page.wait = { a: 1 };
  page.late = () => {};
  root.innerHTML = "<div><p>pending -</p><p>pending -</p></div>";
  let more!: Signal<boolean>;
  hydrate(component(({ signal }) => {
    more = signal(false);
    return () => <div><Waits keys={["a"]} outside={outside} seen={seen} /><Waits keys={["a"]} outside={outside} seen={seen} />{more.value && <Waits keys={["a"]} outside={outside} seen={seen} />}</div>;
  }), root);
  await settled();
  seen[1].refresh();
  // Who comes now doesn't wait for the server either.
  more.value = true;
  await settled();
  page.data.a = "old";
  page.late("");
  await settled();
  same([outside.asked.length, root.textContent, Object.keys(page.data)], [1, "pending -pending -pending -", []]);
  outside.asked[0].answer("new");
  await settled();
  // The server may write it a second time, for another place.
  page.data.a = "old";
  page.late("");
  same([root.textContent, Object.keys(page.data)], ["ready newready newready new", []]);
  through();
  await settled();
  same(outside.asked.length, 1);
  delete page.wait;
  delete page.late;
});

test("what the server sends a second time, for another place that wanted the same, isn't kept", async (root) => {
  const outside = new Outside(), through = writing();
  // (A key of its own: one that was waited for before is known.)
  page.wait = { twice: 1 };
  page.late = () => {};
  root.innerHTML = "<p>pending -</p>";
  hydrate(component(() => () => <Waits keys={["twice"]} outside={outside} seen={[]} />), root);
  for (const what of ["A", "once more"]) {
    page.data.twice = what;
    page.late("");
    await settled();
  }
  same([root.textContent, Object.keys(page.data), outside.asked.length], ["ready A", [], 0]);
  through();
  delete page.wait;
  delete page.late;
});

test("where the server's script held late content back, as somebody is at a field there, nothing is said of it and the app shows it", async (root) => {
  let text!: Signal<string>;
  const held = page as Sent & { kept?: () => void };
  const App = component(({ signal, useData }) => {
    text = signal("");
    const data = useData("held", () => new Promise<string>(() => {}), { late: true });
    return () => <section>{data.state === "ready" && <h1>new</h1>}<input model={text} /><b>{data.value ?? "waits"}</b></section>;
  });
  root.innerHTML = '<!--7--><section><input value=""><b>waits</b></section><!--/7-->';
  const input = root.querySelector("input")!, said: unknown[] = [], { warn } = console;
  input.focus();
  input.value = "Kindred";
  input.setSelectionRange(2, 4);
  page.data.held = "here";
  held.kept = () => {};
  const end = start(App, root);
  await settled();
  same([root.querySelector("input") === input, input.value, text.peek(), document.activeElement === input, input.selectionStart, root.textContent, held.kept === undefined], [true, "Kindred", "Kindred", true, 2, "newhere", true]);
  end();
  // What is wrong afterwards is said as ever.
  root.innerHTML = "<p>other</p>";
  console.warn = (...what: unknown[]) => { said.push(what[0]); };
  start(component(() => () => <p>mine</p>), root)();
  console.warn = warn;
  same(said, ["takeover: the page has"]);
});

test("two apps in one page each ask for themselves", async (root) => {
  const outside = new Outside();
  const App = component(() => () => <Asks as="a" of="k" outside={outside} seen={{}} />);
  const ends: (() => void)[] = [];
  for (let i = 0; i < 2; i++) ends.push(await shown(App, root.appendChild(document.createElement("div"))));
  same(outside.asked.length, 2);
  for (const end of ends) end();
});
