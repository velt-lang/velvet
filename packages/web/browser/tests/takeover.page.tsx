// web: the page isn't what the app would write: a browser's extension or a translator has been at it, or the server knew something else. It is mended, what fits
// is kept, one line says so, and nothing is thrown.

import { type Child, type Define, hydrate, Signal } from "velvet/core";
import { component } from "velvet/web/page";
import { said } from "../cursor";
import { html, press, same, settled, shown, test } from "./kit";

const Row = component<{ of: string }>(({ props }) => () => <li class="row">{props.of}</li>);
const App = component(({ signal }) => {
  const n = signal(1);
  return () => (
    <main title={`n ${n.value}`} lang="en">
      <h1>Hello {n.value}!</h1>
      <ul>{["a", "b", "c"].map((x) => <Row key={x} of={x} />)}</ul>
      <p>{n.value > 1 && <b>more</b>}<button onClick={() => { n.value += 1; }}>add</button></p>
    </main>
  );
});
const right = (n: number, more = ""): string =>
  `<main lang="en" title="n ${n}"><h1>Hello ${n}!</h1><ul><li class="row">a</li><li class="row">b</li><li class="row">c</li></ul><p>${more}<button>add</button></p></main>`;
const shape = (root: HTMLElement): string => {
  const main = root.querySelector("main")!, { title } = main;
  main.removeAttribute("title");
  main.title = title;
  return html(root);
};

/** Takes over `page`, looks at what came of it, and that it is alive. Gives how many of the elements are those that were there, and what was said. */
async function over(root: HTMLElement, page: string): Promise<[kept: number, lines: number]> {
  root.innerHTML = page;
  const were = new Set(root.querySelectorAll("*")), { warn } = console;
  let lines = 0;
  said.once = false;
  console.warn = () => { lines++; };
  try {
    hydrate(App, root);
    await settled();
  } finally {
    console.warn = warn;
  }
  same(shape(root), right(1));
  const kept = [...root.querySelectorAll("*")].filter((e) => were.has(e)).length;
  press(root);
  await settled();
  same(shape(root), right(2, "<b>more</b>"));
  return [kept, lines];
}

const all = 8;
const pages: [what: string, page: (right: string) => string, kept: number, lines: number][] = [
  ["as it was written", (p) => p, all, 0],
  ["another text", (p) => p.replace("Hello 1!", "Hello 27 times"), all, 1],
  ["a text that goes on", (p) => p.replace("Hello 1!", "Hello 1! And more"), all, 1],
  ["a text that is missing", (p) => p.replace("Hello 1!", ""), all, 1],
  ["an element in between", (p) => p.replace("<ul>", "<aside>buy <i>this</i></aside><ul>"), all, 1],
  ["an element before all", (p) => p.replace("<h1>", "<span></span><h1>"), all, 1],
  ["an element at the end, a text and a comment", (p) => p.replace("</main>", "<div>x</div> y<!--z--></main>"), all, 1],
  ["a row too many", (p) => p.replace("</ul>", '<li class="row">d</li></ul>'), all, 1],
  ["a row that is missing", (p) => p.replace('<li class="row">b</li>', ""), all - 1, 1],
  ["another tag", (p) => p.replace("<h1>", "<h2>").replace("</h1>", "</h2>"), all - 1, 1],
  ["another attribute, and one that is missing", (p) => p.replace("n 1", "n 5").replace(' lang="en"', ""), all, 1],
  ["texts in elements of a translator", (p) => p.replace("Hello 1!", "<font><font>Bonjour 1 !</font></font>"), all, 1],
  ["another thing altogether", () => "<table><tr><td>1</table>", 0, 1],
  ["a text alone", () => "down for maintenance", 0, 1],
];
for (const [what, page, kept, lines] of pages) test(`takeover: ${what}`, async (root) => same(await over(root, page(right(1))), [kept, lines]));

test("takeover: what the app knows nothing of stays: an element that is left empty, and what follows the app in the page's body", async (root) => {
  const Empty = component(() => () => <section><div class="map" /></section>);
  root.innerHTML = '<section><div class="map"><canvas></canvas></div></section>';
  hydrate(Empty, root);
  await settled();
  same(root.querySelectorAll("canvas").length, 1);
});

test("takeover: an attribute that the app doesn't give goes", async (root) => {
  const Box = component(() => () => <input disabled={false} title={null as unknown as string} />);
  root.innerHTML = '<input disabled title="x">';
  const { warn } = console;
  console.warn = () => {};
  hydrate(Box, root);
  console.warn = warn;
  await settled();
  same(html(root), "<input>");
});

test("a truth in an aria attribute is its word: at first, after a change, out of a spread, and the bare name", async (root) => {
  const on = new Signal(true);
  const Said = component(() => () => <p aria-busy={on.value} aria-pressed={!on.value} aria-hidden hidden={on.value}><i {...{ "aria-expanded": on.value, "ARIA-Live": !on.value }} aria-atomic /></p>);
  const end = await shown(Said, root);
  const first = html(root);
  on.value = false;
  await settled();
  same([first, html(root)], [
    '<p aria-hidden="true" aria-busy="true" aria-pressed="false" hidden=""><i aria-expanded="true" aria-live="false" aria-atomic="true"></i></p>',
    '<p aria-hidden="true" aria-busy="false" aria-pressed="true"><i aria-expanded="false" aria-live="true" aria-atomic="true"></i></p>',
  ]);
  end();
});

test("takeover: an aria attribute that a server wrote as its word is right, and a bare one is mended", async (root) => {
  const Said = component(() => () => <p aria-busy={true} aria-pressed={false} aria-hidden />);
  const differs: unknown[] = [], { warn } = console;
  console.warn = (...all: unknown[]) => { differs.push(all); };
  root.innerHTML = '<p aria-busy="true" aria-pressed="false" aria-hidden="true"></p>';
  hydrate(Said, root);
  const right = differs.length;
  root.innerHTML = "<p aria-busy aria-hidden></p>";
  hydrate(Said, root);
  console.warn = warn;
  await settled();
  same([right, differs.length > 0, html(root)], [0, true, '<p aria-busy="true" aria-hidden="true" aria-pressed="false"></p>']);
});

test("takeover: what was typed and opened before the script came counts, and isn't mended", async (root) => {
  const Box = component(({ signal }) => {
    const text = signal("a");
    return (): Child => <form><details open={false}><summary>s</summary></details><textarea model={text} /><i>{text.value}</i></form>;
  });
  root.innerHTML = "<form><details><summary>s</summary></details><textarea>a</textarea><i>a</i></form>";
  root.querySelector("details")!.open = true;
  root.querySelector("textarea")!.value = "typed";
  hydrate(Box, root);
  await settled();
  same([root.querySelector("details")!.open, root.querySelector("textarea")!.value, root.querySelector("i")!.textContent], [true, "typed", "typed"]);
});

test("a model may be another one in the next render, on a component and on an input", async (root) => {
  const Field = component<Define.Model<string>>(({ props }) => () => <input model={props.model} title={props.model.value} />);
  let b!: Signal<string>;
  const Box = component(({ signal }) => {
    const a = signal("a"), first = signal(true);
    b = signal("b");
    return () => <p><Field model={first.value ? a : b} /><input model={first.value ? a : () => b.value} /><button onClick={() => { first.value = false; }} /></p>;
  });
  await shown(Box, root);
  const [one, two] = root.querySelectorAll("input"), seen = () => [one.title, one.value, two.value];
  same(seen(), ["a", "a", "a"]);
  press(root);
  await settled();
  same(seen(), ["b", "b", "b"]);
  two.value = "typed";
  two.dispatchEvent(new Event("input"));
  await settled();
  same([b.value, seen()], ["typed", ["typed", "typed", "typed"]]);
});

test("a parent that renders for another reason makes no component render that reads its model", async (root) => {
  let renders = 0, state!: { name: string; other: string };
  const Field = component<Define.Model<string>>(({ props }) => () => { renders++; return <input model={props.model} title={props.model.value} />; });
  const Around = component<Define.Model<string>>(({ props }) => () => <Field model={() => props.model.value} />);
  const Box = component(({ signal }) => {
    const n = signal(0), first = signal(true);
    state = signal({ name: "a", other: "a" });
    return () => <p>{n.value}<Around model={first.value ? () => state.name : () => state.other} /><button onClick={() => { n.value += 1; }} /><b onClick={() => { first.value = false; }} /></p>;
  });
  await shown(Box, root);
  const input = root.querySelector("input")!;
  same([renders, input.value], [1, "a"]);
  press(root);
  await settled();
  same([renders, root.textContent], [1, "1"]);
  // Another place with the same value: nothing to show, but it is the one to hear of and to write to from now on.
  press(root, "b");
  await settled();
  same(renders, 1);
  state.other = "b";
  await settled();
  same([renders, input.value, input.title], [2, "b", "b"]);
  state.name = "c";
  await settled();
  same([renders, input.value], [2, "b"]);
  input.value = "typed";
  input.dispatchEvent(new Event("input"));
  await settled();
  same([state.name, state.other], ["c", "typed"]);
});

test("takeover: what is typed stays when an element in front of its field is missing", async (root) => {
  let text!: Signal<string>;
  const Box = component(({ signal }) => {
    text = signal("");
    return () => <form><b>new</b><i>i</i><label>name <input model={text} /></label><b>mid</b><u>u</u><input title="other" /><u>end</u></form>;
  });
  root.innerHTML = '<form><i>i</i><label>name <input value=""></label><b>mid</b><input title="other"><u>end</u></form>';
  const input = root.querySelector("input")!, other = root.querySelector<HTMLInputElement>("[title]")!, { warn } = console;
  input.value = "typed";
  other.value = "too";
  input.focus();
  console.warn = () => {};
  hydrate(Box, root);
  console.warn = warn;
  await settled();
  same([text.peek(), root.querySelector("input") === input, document.activeElement === input, root.textContent], ["typed", true, true, "newiname miduend"]);
  same([root.querySelector("[title]") === other, other.value], [true, "too"]);
});

test("takeover: a long list whose rows have all lost their first element is mended in one go", async (root) => {
  // (Counted, not timed: how often a node is asked for the next one.)
  const n = 2000, all = Array.from({ length: n }, (_, i) => i);
  const List = component(() => () => <p>{all.map((x) => [<b>{x}</b>, <i>{x}</i>])}</p>);
  root.innerHTML = `<p>${all.map((x) => `<i>${x}</i>`).join("")}</p>`;
  const next = Object.getOwnPropertyDescriptor(Node.prototype, "nextSibling")!, { warn } = console;
  let asked = 0;
  console.warn = () => {};
  Object.defineProperty(Node.prototype, "nextSibling", { ...next, get(this: Node) { asked++; return next.get!.call(this); } });
  try {
    hydrate(List, root);
  } finally {
    Object.defineProperty(Node.prototype, "nextSibling", next);
    console.warn = warn;
  }
  await settled();
  same([root.firstElementChild!.childElementCount, asked < 50 * n], [2 * n, true]);
});

test("takeover: an address that runs goes, however it is written, also when the app gives the same", async (root) => {
  const all = ["javascript:window.bad=1", " JavaScript:window.bad=1", "\u0001javascript:window.bad=1", "java\nscr\tipt\r:window.bad=1", "VBSCRIPT:x", "data:text/html,x"];
  const List = component(() => () => <p>{all.map((x) => <a key={x} href={x}>x</a>)}</p>);
  root.replaceChildren(document.createElement("p"));
  for (const x of all) {
    const a = root.firstElementChild!.appendChild(document.createElement("a"));
    a.setAttribute("href", x);
    a.textContent = "x";
  }
  const { warn } = console;
  console.warn = () => {};
  hydrate(List, root);
  console.warn = warn;
  await settled();
  same(html(root), `<p>${"<a>x</a>".repeat(all.length)}</p>`);
});

test("takeover: a model out of a spread is bound, and what was typed before counts", async (root) => {
  let text!: Signal<string>;
  const Box = component(({ signal }) => {
    text = signal("a");
    return () => <p><input {...{ title: "t", model: text }} /></p>;
  });
  root.innerHTML = '<p><input title="t" value="a"></p>';
  const input = root.querySelector("input")!;
  input.value = "typed";
  hydrate(Box, root);
  await settled();
  same([text.peek(), input.value, root.querySelector("input") === input], ["typed", "typed", true]);
  text.value = "b";
  await settled();
  same(input.value, "b");
});

test("a model out of a spread is let go when a later one has none, and knows what the input is by then", async (root) => {
  let text!: Signal<string>, on!: Signal<boolean>, more!: Signal<Record<string, unknown>>;
  const Box = component(({ signal }) => {
    text = signal("a");
    on = signal(true);
    more = new Signal<Record<string, unknown>>({ model: text });
    return () => <p><input {...(more.value as { title?: string })} /></p>;
  });
  await shown(Box, root);
  const input = root.querySelector("input")!;
  const type = async (x: string): Promise<void> => { input.value = x; input.dispatchEvent(new Event("input")); await settled(); };
  const give = async (x: Record<string, unknown>): Promise<void> => { more.value = x; await settled(); };
  await type("b");
  same(text.peek(), "b");
  for (const none of [{}, { model: null }, { model: undefined, title: "t" }]) {
    await give(none);
    const before = text.peek();
    await type("nobody's");
    same(text.peek(), before);
    text.value = "c";
    await settled();
    same([text.peek(), input.value], ["c", "nobody's"]);
    await give({ model: text });
    same(input.value, "c");
    await type("d");
    same(text.peek(), "d");
  }
  await give({ type: "checkbox", model: on });
  same([input.type, input.checked], ["checkbox", true]);
  input.click();
  await settled();
  same([on.peek(), text.peek()], [false, "d"]);
  on.value = true;
  await settled();
  same(input.checked, true);
});

test("takeover: an element that is missing in front of late content leaves that alone", async (root) => {
  const Late = component(({ useData }) => {
    const data = useData("gone", async () => "x", { late: true });
    return () => <i>{data.match({ pending: () => "waits", ready: (v) => v })}</i>;
  });
  root.innerHTML = "<section><!--7--><i>waits</i><!--/7--><b>end</b></section>";
  const [i, b] = ["i", "b"].map((x) => root.querySelector(x)), { warn } = console;
  console.warn = () => {};
  hydrate(component(() => () => <section><b>new</b><Late /><b>end</b></section>), root);
  console.warn = warn;
  same([root.querySelector("i") === i, root.querySelector("b:last-child") === b, root.textContent], [true, true, "newwaitsend"]);
});

test("takeover of the page's own body leaves what follows the app", async (root) => {
  const was = [...document.body.childNodes], line = document.createElement("hr");
  document.body.replaceChildren(document.createElement("p"), line);
  const warn = console.warn;
  console.warn = () => {};
  hydrate(component(() => () => <p>app</p>), document.body);
  console.warn = warn;
  await settled();
  const seen = html(document.body);
  document.body.replaceChildren(...was);
  same([seen, root.isConnected], ["<p>app</p><hr>", true]);
});
