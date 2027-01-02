// web: pages by their address in a page: `RouterView` with real components, the next page begun unseen while the one before still stands.

import { type Child, component, type Define } from "velvet/core";
import { layout, type LayoutProps, MemoryHistory, type Move, page, type PageProps, pages, route, Router, router, RouterView, number } from "velvet/router";
import { createRouter, Half } from "../routing";
import { html, Outside, press, same, settled, shown, test, unheard } from "./kit";

const home = route("/"), book = route("/books/:id", { query: { page: number(1) } }), bad = route("/bad"), late = route("/late"), shelf = route("/shelves/:shelf"), on = route("/shelves/:shelf/:id");
let said: string[] = [], outside = new Outside(), last: Router;
const say = (what: string): void => { said.push(what); };
const told = (): string[] => said.splice(0);

const Shell = component<LayoutProps>(({ slots, inject, signal, onUnmounted, onMounted }) => {
  const r = inject(router), n = signal(0);
  onMounted(() => say("shell in"));
  onUnmounted(() => say("shell out"));
  return () => <div><nav>{r.place.href} {r.pending ? "…" : "."}</nav><button onClick={() => { n.value++; }}>{n.value}</button>{slots.default?.()}</div>;
});
const Shelf = component<LayoutProps<typeof shelf>>(({ props, slots }) => {
  say(`shelf ${props.params.shelf}`);
  return () => <section>{props.params.shelf} {slots.default?.()}</section>;
});
const Plain = component<{ of: string }>(({ props, onMounted, onUnmounted }) => {
  say(`${props.of} setup`);
  onMounted(() => say(`${props.of} in`));
  onUnmounted(() => say(`${props.of} out`));
  return () => <i>{props.of}</i>;
});
const Home = component(() => () => <Plain of="home" />);
const On = component<PageProps<typeof on>>(({ props }) => () => <Plain of={`on ${props.params.id}`} />);
const Book = component<PageProps<typeof book>>(({ props, useData, inject, onMounted, onUnmounted }) => {
  const r = inject(router), { id } = props.params;
  say(`book ${id} setup at ${r.place.href}`);
  const data = useData(() => `b${id}`, outside.ask);
  onMounted(() => say(`book ${id} in`));
  onUnmounted(() => say(`book ${id} out`));
  return () => <p>{data.match({ ready: (v): Child => `${v} ${props.query.page}` })}</p>;
});
const Bad = component(() => { throw new Error("no such thing"); });
const Late = component(({ useData }) => {
  const data = useData("late", outside.ask, { late: true });
  return () => <p>{data.match({ pending: () => "waits", ready: (v) => v })}</p>;
});
const slow = late;
const all = pages([
  layout(Shell, [
    page(home, Home), page(book, Book), page(late, Late),
    page(bad, Bad, { failed: (e, retry) => <b>{e.message}<button onClick={retry}>again</button></b> }),
    layout(shelf, Shelf, [page(on, On)]),
  ]),
], { missing: component(() => () => <h1>nowhere</h1>) });

const at = (address: string, more?: (r: Router) => void) => component((cx) => {
  last = createRouter(cx as any, { pages: all, history: new MemoryHistory(address) });
  cx.provide(router, last);
  more?.(last);
  return () => <main><RouterView /></main>;
});
async function begin(root: HTMLElement, address: string, more?: (r: Router) => void): Promise<() => void> {
  said = [];
  outside = new Outside();
  const end = await shown(at(address, more), root);
  return end;
}

test("the next page is begun while the old one stands, and takes its place in the layout, which stays", async (root) => {
  const end = await begin(root, "/");
  same([html(root), told()], ["<main><div><nav>/ .</nav><button>0</button><i>home</i></div></main>", ["home setup", "shell in", "home in"]]);
  press(root);
  last.push(book.to({ id: "1" }));
  await settled();
  same([html(root), told()], ["<main><div><nav>/ …</nav><button>1</button><i>home</i></div></main>", ["book 1 setup at /books/1"]]);
  outside.asked[0].answer("One");
  await settled();
  same([html(root), told()], ["<main><div><nav>/books/1 .</nav><button>1</button><p>One 1</p></div></main>", ["home out", "book 1 in"]]);
  // Another query is the same page.
  const p = root.querySelector("p");
  last.push(book.to({ id: "1" }, { page: 2 }));
  await settled();
  same([p === root.querySelector("p"), p!.textContent, outside.asked.length, told()], [true, "One 2", 1, []]);
  last.back();
  last.back();
  await settled();
  same([html(root), told()], ["<main><div><nav>/ .</nav><button>1</button><i>home</i></div></main>", ["home setup", "book 1 out", "home in"]]);
  end();
  same([html(root), told()], ["", ["home out", "shell out"]]);
  // And the router with it: nobody moves it any more, and it hears of nothing.
  const { history } = last.moves, was = last.place.href;
  last.push(late.to());
  last.back();
  history.push("/late");
  history.go(-1);
  await settled();
  same([last.place.href === was, last.pending, told()], [true, false, []]);
});

/** As `at`, with what an app does around each change. */
const changing = (address: string, change: (show: () => void, move: Move) => void) => component((cx) => {
  last = createRouter(cx as any, { pages: all, history: new MemoryHistory(address) }, Object.assign(new Half(), { change }));
  cx.provide(router, last);
  return () => <main><RouterView /></main>;
});

test("an app may stand around a change: the old page stays until it says `show`, and then the new one is there in the same turn", async (root) => {
  said = [];
  outside = new Outside();
  const moves: string[] = [];
  let show = (): void => {};
  const end = await shown(changing("/", (now, { to, from, way }) => { show = now; moves.push(`${way} ${from?.href} ${to.href}`); }), root);
  same([root.querySelector("i")?.textContent, moves], ["home", []]);
  last.push(book.to({ id: "1" }));
  await settled();
  // (Its data first: nobody is to look at a page that stands still.)
  same(moves, []);
  outside.asked[0].answer("One");
  await settled();
  same([moves, root.querySelector("i")?.textContent, last.place.href, last.pending], [["push / /books/1"], "home", "/", true]);
  show();
  await null;
  same([root.querySelector("i"), root.querySelector("p")?.textContent, last.place.href, last.pending], [null, "One 1", "/books/1", false]);
  show();
  await settled();
  // Another query is a change as well, and so is back.
  last.push(book.to({ id: "1" }, { page: 2 }));
  await settled();
  same([moves.at(-1), root.querySelector("p")?.textContent], ["push /books/1 /books/1?page=2", "One 1"]);
  show();
  await null;
  same(root.querySelector("p")?.textContent, "One 2");
  await settled();
  last.back();
  await settled();
  show();
  await null;
  same([moves.at(-1), root.querySelector("p")?.textContent, moves.length, unheard.splice(0)], ["back /books/1?page=2 /books/1", "One 1", 3, []]);
  end();
});

test("a change that comes too late does nothing, and one that throws shows the page all the same", async (root) => {
  said = [];
  const shows: (() => void)[] = [];
  let fails = false;
  const end = await shown(changing("/", (show) => {
    if (fails) throw new Error("no such movement");
    shows.push(show);
  }), root);
  told();
  last.push(on.to({ shelf: "a", id: "1" }));
  await settled();
  last.push(on.to({ shelf: "a", id: "2" }));
  await settled();
  // (The first one has ended without ever having been in its place.)
  same([shows.length, told()], [2, ["shelf a", "on 1 setup", "on 1 out", "shelf a", "on 2 setup"]]);
  shows[0]();
  await settled();
  same([root.querySelector("i")?.textContent, last.place.href], ["home", "/"]);
  shows[1]();
  await settled();
  same([root.querySelector("section")?.textContent, last.place.href], ["a on 2", "/shelves/a/2"]);
  fails = true;
  last.push(home.to());
  await settled();
  same([root.querySelector("i")?.textContent, last.place.href, unheard.splice(0)], ["home", "/", ["no such movement"]]);
  end();
});

test("a change is shown though its app forgets it, refuses it or throws after it, and never twice", async (root) => {
  let change: (show: () => void) => unknown = () => {};
  const wait = globalThis.setTimeout, late: (() => void)[] = [], gone: unknown[] = [], stop = globalThis.clearTimeout;
  // (Numbers that no browser gives, so that every other timer stays the browser's: a page of another test may still have one.)
  (globalThis as any).setTimeout = (run: () => void, ms: number) => (ms === 5000 ? -late.push(run) : wait(run, ms));
  (globalThis as any).clearTimeout = (id: number) => { if (id < 0) gone.push(id); else stop(id); };
  try {
    const seen: string[] = [];
    const end = await shown(changing("/", (show) => change(show) as void), root);
    last.afterEach(({ to }) => seen.push(to.href));
    last.push(slow.to());
    await settled();
    same([root.querySelector("i")?.textContent, last.pending, late.length, gone], ["home", true, 1, []]);
    late[0]();
    await settled();
    same([root.querySelector("p")?.textContent, last.pending, gone], ["waits", false, [-1]]);
    change = async () => { await null; throw new Error("refused"); };
    last.push(home.to());
    await settled();
    same([root.querySelector("i")?.textContent, last.pending, unheard.splice(0)], ["home", false, ["refused"]]);
    change = (show) => { show(); throw new Error("after it"); };
    last.push(on.to({ shelf: "a", id: "1" }));
    await settled();
    same([root.querySelector("i")?.textContent, unheard.splice(0)], ["on 1", ["after it"]]);
    same(seen, ["/late", "/", "/shelves/a/1"]);
    // One that is given up, by another change or with the app, waits for nothing any more.
    change = () => {};
    last.push(home.to());
    await settled();
    const before = gone.length;
    end();
    same([gone.length > before, last.pending], [true, false]);
  } finally {
    Object.assign(globalThis, { setTimeout: wait, clearTimeout: stop });
  }
});

test("a place that goes while a change is held gives it up: nothing is shown in what isn't there", async (root) => {
  const shows: (() => void)[] = [];
  let there!: { value: boolean };
  said = [];
  const App = component((cx) => {
    there = cx.signal(true);
    last = createRouter(cx as any, { pages: all, history: new MemoryHistory("/") }, Object.assign(new Half(), { change: (show: () => void) => { shows.push(show); } }));
    cx.provide(router, last);
    return () => <main>{there.value && <RouterView />}</main>;
  });
  const end = await shown(App, root);
  told();
  last.push(on.to({ shelf: "a", id: "1" }));
  await settled();
  same([shows.length, last.pending], [1, true]);
  there.value = false;
  await settled();
  same([last.pending, last.place.href, told()], [false, "/", ["shelf a", "on 1 setup", "on 1 out", "home out", "shell out"]]);
  there.value = true;
  await settled();
  shows[0]();
  await settled();
  same([root.querySelector("i")?.textContent, last.place.href, last.pending], ["home", "/", false]);
  last.push(on.to({ shelf: "a", id: "2" }));
  await settled();
  shows[1]();
  await settled();
  same([root.querySelector("i")?.textContent, last.place.href], ["on 2", "/shelves/a/2"]);
  end();
});

test("a page that is given up before it was shown ends without ever having been in its place", async (root) => {
  const end = await begin(root, "/");
  told();
  last.push(book.to({ id: "1" }));
  last.push(on.to({ shelf: "a", id: "2" }));
  await settled();
  same([root.querySelector("section")!.textContent, outside.asked[0].signal.aborted, told()], ["a on 2", true, ["book 1 setup at /books/1", "book 1 out", "shelf a", "on 2 setup", "home out", "on 2 in"]]);
  // Another page in the inner layout: both layouts stay. Then the whole app ends, and what is under way with it.
  const section = root.querySelector("section");
  last.push(on.to({ shelf: "a", id: "3" }));
  await settled();
  same([section === root.querySelector("section"), told()], [true, ["on 3 setup", "on 2 out", "on 3 in"]]);
  last.push(book.to({ id: "4" }));
  const through = last.settled();
  end();
  await through;
  same([outside.asked[1].signal.aborted, last.pending, told()], [true, false, ["book 4 setup at /books/4", "book 4 out", "on 3 out", "shell out"]]);
});

test("a page that fails has its own fallback, in its layout; one goes on from there, and a load that fails is shown there too", async (root) => {
  const seen: string[] = [];
  const end = await begin(root, "/", (r) => r.afterEach(({ to }) => seen.push(to.href)));
  last.push(bad.to());
  await settled();
  same(seen, ["/", "/bad"]);
  same(root.querySelector("div")!.lastElementChild!.outerHTML, "<b>no such thing<button>again</button></b>");
  last.push(late.to());
  await settled();
  same([root.querySelector("p")!.textContent, last.pending, root.querySelector("b")], ["waits", false, null]);
  end();
});

test("an address that nobody has, and a guard that waits before the first page", async (root) => {
  let let_in: (v: null) => void = () => {};
  const end = await begin(root, "/nowhere", (r) => r.beforeEach(() => new Promise<null>((done) => { let_in = done; })));
  same([html(root), last.pending], ["<main></main>", true]);
  let_in(null);
  await settled();
  same([html(root), last.pending], ["<main><h1>nowhere</h1></main>", false]);
  end();
});

test("a way back that isn't finished leaves the address with the page that is shown", async (root) => {
  const end = await begin(root, "/");
  last.push(late.to());
  await settled();
  const h = last.moves.history;
  const throws = last.beforeEach(({ way }) => { if (way === "back") throw new Error("no"); return null; });
  last.back();
  await settled();
  same([last.place.href, h.address, h.canGoBack, last.pending, unheard.splice(0)], ["/late", "/late", true, false, ["no"]]);
  throws();
  last.moves.fault.value = null;
  const waits = last.beforeEach(({ way }) => (way === "back" ? new Promise<null>(() => {}) : null));
  last.back();
  await settled();
  same([last.place.href, h.address, last.pending], ["/late", "/", true]);
  last.push(late.to());
  await settled();
  same([last.place.href, h.address, h.canGoBack, last.pending], ["/late", "/late", true, false]);
  waits();
  end();
});

test("afterEach hears of it once the page is in its place, and what a component asks for ends with it", async (root) => {
  const seen: string[] = [];
  const end = await begin(root, "/", (r) => r.afterEach(({ to, way }) => seen.push(`${way} ${to.href} ${root.querySelector("i, p")?.textContent}`)));
  last.push(on.to({ shelf: "a", id: "2" }));
  await settled();
  last.replace(late.to());
  await settled();
  same(seen, ["start / home", "push /shelves/a/2 on 2", "replace /late waits"]);
  end();
  same(last.moves.after.value.length, 0);
});

test("what a guard throws is shown by the scope around the pages, and its retry goes on from where one was", async (root) => {
  let fails = true;
  const Pages = component(({ errorScope }) => {
    errorScope({ fallback: (e, retry) => <b>{e.message}<button onClick={retry}>again</button></b> });
    return () => <RouterView />;
  });
  const App = component((cx) => {
    last = createRouter(cx as any, { pages: all, history: new MemoryHistory("/") });
    cx.provide(router, last);
    last.beforeEach(({ way }) => { if (fails && way === "push") throw new Error("no connection"); return null; });
    return () => <Pages />;
  });
  const end = await shown(App, root);
  last.push(late.to());
  await settled();
  same([html(root), last.place.href], ["<b>no connection<button>again</button></b>", "/"]);
  fails = false;
  press(root);
  await settled();
  same(root.querySelector("i")?.textContent, "home");
  last.push(late.to());
  await settled();
  same(root.querySelector("p")?.textContent, "waits");
  end();
});

test("a layout that shows its slot later has the page that is the one by then", async (root) => {
  const open = ((): { value: boolean } => { let of!: { value: boolean }; const Get = component(({ signal }) => { of = signal(false); return () => null; }); void shown(Get, root.appendChild(document.createElement("div"))); return of; })();
  const Gate = component<LayoutProps>(({ slots }) => () => <div>{open.value ? slots.default?.() : "closed"}</div>);
  const table = pages([layout(Gate, [page(home, Home), page(on, On)])]);
  const App = component((cx) => {
    last = createRouter(cx as any, { pages: table, history: new MemoryHistory("/") });
    cx.provide(router, last);
    return () => <RouterView />;
  });
  const place = root.appendChild(document.createElement("div")), seen: string[] = [];
  const end = await shown(App, place);
  const off = last.afterEach(({ to }) => seen.push(to.href));
  said = [];
  last.push(on.to({ shelf: "a", id: "1" }));
  await settled();
  same([place.textContent, last.place.href, told(), seen], ["closed", "/shelves/a/1", [], ["/shelves/a/1"]]);
  open.value = true;
  await settled();
  same([place.textContent, told(), seen], ["on 1", ["on 1 setup", "on 1 in"], ["/shelves/a/1"]]);
  last.push(home.to());
  await settled();
  same(place.textContent, "home");
  open.value = false;
  await settled();
  told();
  last.push(on.to({ shelf: "a", id: "1" }));
  await settled();
  // (Nothing is set up where nobody would show it.)
  same([place.textContent, last.place.href, last.pending, told()], ["closed", "/shelves/a/1", false, []]);
  off();
  end();
});
