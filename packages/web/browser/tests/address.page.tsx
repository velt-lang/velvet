// web: velvet/web/router in a page, with the browser's own history: links, back and forward, the title, the focus and how far the page is scrolled.

import { component } from "velvet/core";
import { start } from "../lib";
import { page as page_ } from "velvet/core/page/sent";
import { layout, type LayoutProps, page, type PageProps, pages, route, Router, router, RouterView, text } from "velvet/router";
import { Link, RouterProvider } from "velvet/web/router";
import { html, patient, press, rested, same, settled, shown, test, unheard } from "./kit";

const home = route("/"), book = route("/books/:id", { query: { q: text() } }), form = route("/form"), auto = route("/auto"), shut = route("/shut"), taken = route("/taken");
let r: Router, unsaved: { value: boolean }, may: () => boolean, asked: string[] = [];

const Shell = component<LayoutProps>(({ slots, inject }) => {
  r = inject(router);
  return () => (
    <div>
      <nav>
        <Link to={home.to()} within id="home">Home</Link>
        <Link to={book.to({ id: "1" })} id="one" class="b" title="First">One</Link>
        <Link to={book.to({ id: "2" })} id="two" replace scroll={false}>Two</Link>
      </nav>
      {slots.default?.()}
    </div>
  );
});
const Tall = component<{ of: string }>(({ props }) => () => <section><h1>{props.of}</h1><div style="height:5000px">.</div><p id="notes">notes</p></section>);
const Book = component<PageProps<typeof book>>(({ props }) => () => <Tall of={`book ${props.params.id}${props.query.q}`} />);
const Taken = component(() => () => <Link to={home.to()} id="taken"><b onClick={(e) => e.preventDefault()}>in</b></Link>);
const Form = component(({ signal }) => {
  const s = signal(false);
  unsaved = s;
  r.beforeLeave(() => s.value, () => { asked.push(location.pathname); return may(); });
  return () => <i>form</i>;
});
const table = pages([
  layout(Shell, [
    page(home, component(() => () => <Tall of="home" />), { title: "Home" }),
    page(book, Book, { title: ({ params }) => `Book ${params.id}` }),
    page(form, Form),
    page(taken, Taken),
    page(auto, component(() => () => <section><b>first</b><input id="in" autofocus /></section>)),
    page(shut, component(() => () => <i>in</i>), { beforeEnter: () => { asked.push("shut"); return null; } }),
  ]),
]);
const App = component(() => () => <RouterProvider pages={table} base="/shop/" />);

/** The app at `address`, as if the browser had just come there. */
async function at(address: string, root: HTMLElement, state: unknown = null): Promise<() => void> {
  asked = [];
  may = () => true;
  history.replaceState(state, "", address);
  const end = await shown(App, root);
  return () => { end(); history.replaceState(null, "", "/"); document.title = "tests"; };
}
/** After the browser went somewhere by itself. */
async function gone(go: () => void): Promise<void> {
  const there = new Promise((done) => addEventListener("popstate", done, { once: true }));
  go();
  await there;
  await settled();
}
/** Once `is` says so, for what the browser does in its own time. */
async function until(is: () => boolean): Promise<void> {
  for (let i = 0; !is(); i++) {
    if (i > 200) throw new Error(`never: ${is}`);
    await new Promise((done) => setTimeout(done, 10));
  }
  await settled();
}
const here = (): string => location.pathname + location.search + location.hash;
const seen = (root: Element): string => root.querySelector("h1, i, b")!.textContent!;

test("a link is an <a href>, and a plain click changes the page here", async (root) => {
  const end = await at("/shop", root);
  same([root.querySelector("#one")!.outerHTML, root.querySelector("#home")!.getAttribute("aria-current")],
    ['<a href="/shop/books/1" class="b" id="one" title="First">One</a>', "page"]);
  same([seen(root), document.title], ["home", "Home"]);
  press(root, "#one");
  await settled();
  same([seen(root), here(), document.title, root.querySelector("#one")!.getAttribute("aria-current"), root.querySelector("#home")!.getAttribute("aria-current"), r.canGoBack],
    ["book 1", "/shop/books/1", "Book 1", "page", "page", true]);
  await gone(() => history.back());
  same([seen(root), here(), document.title, root.querySelector("#one")!.hasAttribute("aria-current"), r.canGoBack], ["home", "/shop", "Home", false, false]);
  await gone(() => r.forward());
  same([seen(root), here()], ["book 1", "/shop/books/1"]);
  end();
  // (An app that has ended goes nowhere.)
  history.replaceState(null, "", "/elsewhere");
  r.push(form.to());
  await settled();
  same(here(), "/elsewhere");
  history.replaceState(null, "", "/");
});

test("what a click asks of the browser the browser does", async (root) => {
  const end = await at("/shop/", root);
  const all: boolean[] = [], look = (e: Event): void => { all.push(e.defaultPrevented); e.preventDefault(); };
  root.addEventListener("click", look);
  const one = root.querySelector("#one")!, click = (more: MouseEventInit): void => { one.dispatchEvent(new MouseEvent("click", { bubbles: true, cancelable: true, ...more })); };
  for (const more of [{ ctrlKey: true }, { metaKey: true }, { shiftKey: true }, { altKey: true }, { button: 1 }]) click(more);
  await settled();
  same([all, here()], [[false, false, false, false, false], "/shop/"]);
  click({});
  await settled();
  same([all.at(-1), here()], [true, "/shop/books/1"]);
  // Somebody in the link has taken the click.
  r.push(taken.to());
  await settled();
  press(root, "#taken b");
  await settled();
  same(here(), "/shop/taken");
  end();
});

test("the focus goes to the beginning of what is new, or to what wants it; the title is read out", async (root) => {
  const end = await at("/shop/", root);
  // (What wants it further on, outside of what is new, doesn't get it.)
  const beside = root.querySelector("nav")!.parentElement!.appendChild(document.createElement("input"));
  beside.setAttribute("autofocus", "");
  same([document.activeElement === document.body, document.querySelector("[aria-live]")], [true, null]);
  press(root, "#one");
  await settled();
  const section = root.querySelector("section");
  same([document.activeElement === section, section!.tabIndex, document.querySelector("[aria-live]")!.textContent], [true, -1, "Book 1"]);
  // For another query nothing of that.
  root.querySelector<HTMLElement>("#two")!.focus();
  r.push(book.to({ id: "1" }, { q: "x" }));
  await settled();
  same([seen(root), (document.activeElement as HTMLElement).id], ["book 1x", "two"]);
  r.push(auto.to());
  await settled();
  same((document.activeElement as HTMLElement).id, "in");
  end();
  same(document.querySelector("[aria-live]"), null);
});

test("a new page begins at its top or at the #id; back and forward go to where it was", async (root) => {
  const end = await at("/shop/", root);
  scrollTo(0, 1200);
  press(root, "#one");
  await settled();
  same(scrollY, 0);
  scrollTo(0, 700);
  r.push(book.to({ id: "1" }, { q: "y" }));
  await settled();
  same(scrollY, 700);
  r.push(book.to({ id: "3" }).at("notes"));
  await settled();
  same(scrollY > 1500, true);
  await gone(() => history.back());
  same([here(), scrollY], ["/shop/books/1?q=y", 700]);
  await gone(() => history.go(-2));
  same([here(), scrollY], ["/shop/", 1200]);
  // A link that leaves it as it is, in the place of this entry.
  press(root, "#two");
  await settled();
  same([seen(root), here(), scrollY, r.canGoBack], ["book 2", "/shop/books/2", 1200, false]);
  // The #id alone.
  r.push(book.to({ id: "2" }).at("notes"));
  await settled();
  same([scrollY > 1500, here()], [true, "/shop/books/2#notes"]);
  await gone(() => history.back());
  same(scrollY, 1200);
  // A plain link to one in the page is the browser's, and an entry as any other.
  await gone(() => { location.hash = "notes"; });
  same([r.place.href, r.canGoBack], ["/books/2#notes", true]);
  scrollTo(0, 300);
  await gone(() => history.back());
  // (And has nothing of the one that was ahead here before.)
  await gone(() => { location.hash = "notes"; });
  same(scrollY > 1500, true);
  end();
});

test("a jump to another entry of the same address goes to where that one was", async (root) => {
  const end = await at("/shop/", root);
  scrollTo(0, 1200);
  press(root, "#one");
  await settled();
  r.push(home.to());
  await settled();
  scrollTo(0, 300);
  await gone(() => history.go(-2));
  same([here(), scrollY], ["/shop/", 1200]);
  await gone(() => history.go(2));
  same([here(), scrollY], ["/shop/", 300]);
  end();
});

test("a page that is loaded anew finds its entry and how far it was scrolled", async (root) => {
  const end = await at("/shop/", root);
  press(root, "#one");
  await settled();
  scrollTo(0, 900);
  const state = history.state;
  end();
  scrollTo(0, 0);
  const again = await at("/shop/books/1", root, state);
  same([scrollY, r.canGoBack, history.scrollRestoration], [900, true, "manual"]);
  again();
  // One that somebody comes to anew has nothing to find.
  scrollTo(0, 0);
  const other = await at("/shop/", root);
  same([scrollY !== 0, r.canGoBack], [false, false]);
  other();
  same(history.scrollRestoration, "auto");
});

test("the browser's back is undone before one is asked, and gone again after a yes", async (root) => {
  const end = await at("/shop/", root);
  r.push(form.to());
  await settled();
  unsaved.value = true;
  may = () => false;
  history.back();
  await until(() => asked.length === 1 && !r.pending);
  same([asked, here(), seen(root), r.place.href, r.canGoBack], [["/shop/form"], "/shop/form", "form", "/form", true]);
  may = () => true;
  history.back();
  await until(() => seen(root) === "home" && !r.pending);
  same([asked, here(), r.canGoBack], [["/shop/form", "/shop/form"], "/shop/", false]);
  // The entry one left is still ahead, with its own address.
  r.forward();
  await until(() => seen(root) === "form");
  same(here(), "/shop/form");
  // And nothing is ahead of that.
  r.forward();
  await settled();
  same([here(), r.pending], ["/shop/form", false]);
  end();
});

/** How often a change was tried that `refusing` refused. */
let tried = 0;
/** What a browser does past its limit: Safari throws, Chrome drops changes and steps without a word. Gives what ends it. */
function refusing(how: "throws" | "drops"): () => void {
  tried = 0;
  const no = (): void => { tried++; if (how === "throws") throw new DOMException("too many changes", "SecurityError"); };
  Object.assign(history, { pushState: no, replaceState: no, go: () => {} });
  return () => { for (const name of ["pushState", "replaceState", "go"]) delete (history as any)[name]; };
}
for (const how of ["throws", "drops"] as const) test(`addresses that the browser refuses are written once it takes some again, several new ones as one: it ${how}`, async (root) => {
  const end = await at("/shop/", root);
  press(root, "#one");
  await settled();
  const places = history.length;
  const takes = refusing(how);
  for (const q of ["a", "ab", "abc"]) {
    r.replace(book.to({ id: "1" }, { q }));
    await settled();
    same([seen(root), r.place.href, here()], [`book 1${q}`, `/books/1?q=${q}`, "/shop/books/1"]);
  }
  // (Each try counts against the browser's limit: it isn't asked again for each letter.)
  same(tried, 1);
  takes();
  await until(() => here() === "/shop/books/1?q=abc");
  same([history.state.velvet, history.length], [1, places]);
  // All taken out again while it refuses: what is written in the end is that, and not the letters.
  const again = refusing(how);
  for (const to of [book.to({ id: "1" }, { q: "x" }), book.to({ id: "1" }, { q: "abc" })]) {
    r.replace(to);
    await settled();
  }
  again();
  await new Promise((done) => setTimeout(done, 1200));
  same(here(), "/shop/books/1?q=abc");
  const last = refusing(how);
  r.push(form.to());
  await settled();
  r.push(book.to({ id: "3" }));
  await settled();
  same([seen(root), here(), r.canGoBack], ["book 3", "/shop/books/1?q=abc", true]);
  last();
  await until(() => here() === "/shop/books/3");
  same([history.state.velvet, history.length, seen(root)], [2, places + 1, "book 3"]);
  await gone(() => history.back());
  same([seen(root), here()], ["book 1abc", "/shop/books/1?q=abc"]);
  end();
});

test("a step from an entry that the browser refused leads to the one before it, whoever takes it", async (root) => {
  const end = await at("/shop/", root);
  press(root, "#one");
  await settled();
  // (The browser is there already for the router's own: and a step of none would load the page anew.)
  const still = (): void => {
    const steps: number[] = [];
    Object.assign(history, { go: (by: number) => void steps.push(by) });
    r.back();
    delete (history as any).go;
    same(steps, []);
  };
  for (const back of [still, () => history.back()]) {
    const takes = refusing("drops");
    r.push(form.to());
    await settled();
    same([seen(root), here()], ["form", "/shop/books/1"]);
    takes();
    back();
    await until(() => seen(root) === "book 1" && !r.pending && history.state.velvet === 1);
    same([here(), r.canGoBack], ["/shop/books/1", true]);
  }
  end();
});

test("a step that the browser never takes is given up, and the next one goes", async (root) => {
  const end = await at("/shop/", root);
  press(root, "#one");
  await settled();
  const takes = refusing("drops");
  r.back();
  await until(() => !r.pending);
  same([seen(root), here()], ["book 1", "/shop/books/1"]);
  takes();
  r.back();
  await until(() => seen(root) === "home" && !r.pending);
  same([here(), r.canGoBack], ["/shop/", false]);
  end();
});

test("an app that has ended writes no address that was refused", async (root) => {
  const end = await at("/shop/", root), takes = refusing("drops");
  r.push(form.to());
  await settled();
  takes();
  end();
  await new Promise((done) => setTimeout(done, 1200));
  same(here(), "/");
});

test("two steps back in one turn are two, and one too many leads nowhere that is waited for", async (root) => {
  const end = await at("/shop/", root);
  for (const to of [book.to({ id: "1" }), shut.to(), form.to()]) {
    r.push(to);
    await settled();
  }
  r.back();
  r.back();
  await until(() => seen(root) === "book 1" && !r.pending);
  same([here(), r.canGoBack], ["/shop/books/1", true]);
  r.forward();
  r.forward();
  r.forward();
  await until(() => seen(root) === "form" && !r.pending);
  same([here(), r.pending], ["/shop/form", false]);
  end();
});

test("back, and at once somewhere else: the page one was at is the one before it", async (root) => {
  const end = await at("/shop/", root);
  press(root, "#one");
  await settled();
  r.back();
  r.push(shut.to());
  await until(() => seen(root) === "in" && !r.pending);
  same(here(), "/shop/shut");
  await gone(() => history.back());
  same([here(), seen(root)], ["/shop/books/1", "book 1"]);
  end();
});

test("a tab that closes is held only while something isn't saved", async (root) => {
  const all: string[] = [], { addEventListener: add, removeEventListener: remove } = window;
  window.addEventListener = (...given: any) => { if (given[0] === "beforeunload") all.push("+"); (add as any).apply(window, given); };
  window.removeEventListener = (...given: any) => { if (given[0] === "beforeunload") all.push("-"); (remove as any).apply(window, given); };
  const end = await at("/shop/form", root);
  const closes = (): boolean => dispatchEvent(new Event("beforeunload", { cancelable: true }));
  same([all.join(""), closes()], ["", true]);
  unsaved.value = true;
  await settled();
  same([all.join(""), closes()], ["+", false]);
  unsaved.value = false;
  await settled();
  same([all.join(""), closes()], ["+-", true]);
  unsaved.value = true;
  await settled();
  end();
  same([all.join(""), closes()], ["+-+-", true]);
  Object.assign(window, { addEventListener: add, removeEventListener: remove });
});

test("resolve takes a whole address of this app, and no other", async (root) => {
  const end = await at("/shop/", root);
  const { origin } = location, to = (address: string): string | null => r.resolve(address)?.href ?? null;
  same([to(`${origin}/shop/books/7?q=a`), to("/shop/books/7"), to("/books/7"), to(`${origin}/shop`), to(`${origin}/books/7`), to(`${origin}.elsewhere.example/shop/books/7`), to("https://elsewhere.example/shop/books/7"), to("//shop/books/7")],
    ["/books/7?q=a", "/books/7", "/books/7", "/", null, null, null, null]);
  end();
});

test("an address outside of its base is none of the app's", async (root) => {
  const end = await at("/shopbooks/1", root);
  same([html(root), here()], ["", "/shopbooks/1"]);
  end();
});

test("a server's page is taken over: its guards have run there, and its elements stay", async (root) => {
  const first = await at("/shop/shut", root), written = html(root);
  same([seen(root), asked], ["in", ["shut"]]);
  first();
  root.innerHTML = written;
  const a = root.querySelector("#one");
  asked = [];
  history.replaceState(null, "", "/shop/shut");
  // (What a server sends whose guards let one in.)
  page_.data["velvet/router"] = "in";
  // (As `hydrate` does, which gives nothing that ends it: and this one would hear of the next tests' steps.)
  const end = start(App, root);
  await settled();
  same([html(root) === written, root.querySelector("#one") === a, asked, r.pending], [true, true, [], false]);
  press(root, "#one");
  await settled();
  same([seen(root), document.title], ["book 1", "Book 1"]);
  end();
  // Where a guard said on the server that there is no such page, its script hears of it.
  root.innerHTML = "nobody";
  asked = [];
  page_.data["velvet/router"] = "missing";
  history.replaceState(null, "", "/shop/shut");
  const other = start(component(() => () => <RouterProvider pages={pages([page(shut, Form, { beforeEnter: () => { asked.push("shut"); return null; } })], { missing: component(() => () => "nobody") })} base="/shop" />), root);
  await settled();
  same([root.textContent, asked, Object.hasOwn(page_.data, "velvet/router")], ["nobody", [], false]);
  other();
  history.replaceState(null, "", "/");
});

for (const said of ["in", "missing", "asks"]) test(`an app's pages in late content ask their guards again and show nothing before: the server said ${said}`, async (root) => {
  // (Its word is for the address of then, and nobody knows that it still is that one.)
  let lets!: () => void, times = 0;
  const guarded = pages([page(shut, component(() => () => <p>secret</p>), { beforeEnter: () => { times++; return new Promise((done) => { lets = () => done(null); }); } })]);
  Object.defineProperty(document, "readyState", { value: "loading", configurable: true });
  page_.wait = { menu: 1 };
  page_.late = () => {};
  root.innerHTML = "<!--7-->waits<!--/7-->";
  history.replaceState(null, "", "/shop/shut");
  const Late = component(({ useData }) => {
    const menu = useData("menu", () => new Promise<string>(() => {}), { late: true });
    return () => (menu.state === "ready" ? <RouterProvider pages={guarded} base="/shop" /> : "waits");
  });
  const end = start(Late, root);
  await settled();
  Object.assign(page_.data, { menu: "there", "velvet/router": said });
  page_.late("7");
  const first = root.textContent;
  await settled();
  const before = [first, root.textContent, times];
  lets();
  await settled();
  const after = [root.textContent, times];
  end();
  delete (document as unknown as { readyState?: string }).readyState;
  document.dispatchEvent(new Event("DOMContentLoaded"));
  delete page_.wait;
  delete page_.late;
  delete page_.data["velvet/router"];
  history.replaceState(null, "", "/");
  same([before, after], [["", "", 1], ["secret", 1]]);
});

for (const [what, sends] of [
  ["its guard failed there", () => { page_.failed = { "velvet/router": "no connection" }; }],
  ["it sends elsewhere, too late for the server", () => { page_.data["velvet/router"] = "asks"; }],
  ["nobody knows what it said", () => { page_.data["velvet/router"] = ""; }],
  ["it said nothing of guards", () => {}],
] as [string, () => void][]) test(`a server's page whose guards let nobody in asks them again, and shows nothing before: ${what}`, async (root) => {
  let goes!: () => void;
  asked = [];
  const guarded = pages([
    page(home, component(() => () => <p>home</p>)),
    page(shut, component(() => { asked.push("made"); return () => <p>secret</p>; }), { beforeEnter: () => { asked.push("guard"); return new Promise((done) => { goes = () => done(home.to()); }); } }),
  ]);
  history.replaceState(null, "", "/shop/shut");
  root.innerHTML = "<p>of the server</p>";
  sends();
  const end = start(component(() => () => <RouterProvider pages={guarded} base="/shop" />), root);
  await settled();
  const before = [root.textContent, here(), ...asked];
  goes();
  await settled();
  const after = [root.textContent, here(), ...asked];
  end();
  history.replaceState(null, "", "/");
  delete page_.failed;
  // (That the server's page isn't what stands here is told while one develops.)
  unheard.length = 0;
  same([before, after], [["", "/shop/shut", "guard"], ["home", "/shop/", "guard"]]);
});

test("an address stays as it came while one is there, with what its route doesn't know of the query", async (root) => {
  const end = await at("/shop/books/7?utm_source=x&q=a", root);
  same([r.place.href, here()], ["/books/7?q=a", "/shop/books/7?utm_source=x&q=a"]);
  r.push(home.to());
  await settled();
  same(here(), "/shop/");
  // Back to it as well; and with it goes nothing anywhere else.
  await gone(() => history.back());
  same([r.place.href, here()], ["/books/7?q=a", "/shop/books/7?utm_source=x&q=a"]);
  r.replace(book.to({ id: "8" }));
  await settled();
  same(here(), "/shop/books/8");
  end();
  // Other slashes are put right, and the query is kept by that.
  const other = await at("/shop/books//7/?utm_source=x", root);
  same([r.place.href, here()], ["/books/7", "/shop/books/7?utm_source=x"]);
  other();
});

test("an id with a percent sign is the same one for who comes there by the address", async (root) => {
  for (const id of ["100%", "%41", "50%25", "å%"]) {
    const end = await at(`/shop${book.to({ id }).href}`, root);
    same([seen(root), r.place.href], [`book ${id}`, book.to({ id }).href]);
    end();
  }
});

test("an id that can't be decoded, on a page that nobody has", async (root) => {
  let mine!: Router;
  const Gets = component(({ inject }) => { mine = inject(router); return () => null; });
  const none = pages([page(home, component(() => () => <p>home</p>))], { missing: component(() => () => <p>nobody</p>) });
  const Box = component(({ errorScope }) => {
    errorScope({ fallback: (e) => <b>{e.message}</b> });
    return () => <RouterProvider pages={none}><Gets /><RouterView /></RouterProvider>;
  });
  history.replaceState(null, "", "/nowhere#%zz");
  const end = await shown(Box, root);
  const first = [mine.place.href, root.textContent];
  end();
  history.replaceState(null, "", "/");
  same(first, ["/nowhere#%zz", "nobody"]);
});

test("who is writing in a layout's field goes on writing when the page changes", async (root) => {
  const end = await at("/shop/", root);
  const find = root.querySelector("nav")!.appendChild(document.createElement("input"));
  find.focus();
  r.replace(book.to({ id: "1" }));
  await settled();
  same([seen(root), document.activeElement === find, document.querySelector("[aria-live]")!.textContent], ["book 1", true, "Book 1"]);
  // A box to tick is no field to write in.
  find.type = "checkbox";
  r.replace(book.to({ id: "2" }));
  await settled();
  same(document.activeElement === root.querySelector("section"), true);
  end();
});

test("two apps of one origin each keep their own scrolling", async (root) => {
  const end = await at("/shop/", root);
  press(root, "#one");
  await settled();
  const mine = sessionStorage.getItem("velvet /shop");
  dispatchEvent(new Event("pagehide"));
  same([sessionStorage.getItem("velvet /shop") !== mine, sessionStorage.getItem("velvet /admin")], [true, null]);
  end();
});

// Changes by chance, as packages/router/tests/chance.test.velt has them, over the browser's own history and with real components.
const slow = route("/slow/:id"), ask = route("/ask/:how");
let answers: (() => void)[] = [], dice: (n: number) => number = () => 0;
const Slow = component<PageProps<typeof slow>>(({ props, useData }) => {
  const data = useData(() => `slow${props.params.id}`, () => new Promise<string>((done) => answers.push(() => done("there"))));
  return () => <h1>slow {props.params.id}{data.value === undefined ? "?" : ""}</h1>;
});
const somewhere = () => [home.to(), book.to({ id: `${dice(2)}` }), slow.to({ id: `${dice(2)}` }), ask.to({ how: ["throws", "waits", "sends", "lets"][dice(4)] })][dice(4)];
const chance = pages([
  layout(Shell, [
    page(home, component(() => () => <h1>home</h1>)),
    page(book, component<PageProps<typeof book>>(({ props }) => () => <h1>book {props.params.id}</h1>)),
    page(slow, Slow),
    page(ask, component<PageProps<typeof ask>>(({ props }) => () => <h1>ask {props.params.how}</h1>), {
      beforeEnter: ({ params: { how } }) => {
        if (how === "throws") throw new Error("a guard");
        return how === "sends" ? home.to() : how === "waits" ? new Promise<null>((done) => answers.push(() => done(null))) : null;
      },
    }),
  ]),
]);
const Chance = component(({ errorScope }) => {
  errorScope({ fallback: (_, retry) => { queueMicrotask(retry); return null; } });
  return () => <RouterProvider pages={chance} base="/shop" />;
});

test("by chance: the page, its place and the browser's address agree once all is quiet", async (root) => {
  const names = (href: string): string => (href === "/" ? "home" : href.slice(1).replace("books", "book").replace("/", " "));
  for (let seed = 1; seed <= (patient() ? 8 : 40); seed++) {
    await rested();
    let now = seed * 7919;
    dice = (n) => Math.floor(((now = (now * 16807) % 2147483647) / 2147483647) * n);
    history.replaceState(null, "", "/shop/");
    answers = [];
    const end = await shown(Chance, root), done: string[] = [];
    // (Entries enough, so that no step leads out of this run's.)
    for (let i = 0; i < 6; i++) {
      r.push(book.to({ id: `${i % 2}` }));
      await settled();
    }
    for (let i = 0; i < 14; i++) {
      const to = somewhere();
      const acts: [string, () => void][] = [
        [`push ${to.href}`, () => r.push(to)], [`push ${to.href}`, () => r.push(to)], [`push ${to.href}`, () => r.push(to)], [`replace ${to.href}`, () => r.replace(to)],
        ["back", () => { if (history.state.velvet > 3) r.back(); }], ["two back", () => { if (history.state.velvet > 4) { r.back(); r.back(); } }], ["forward", () => r.forward()], ["the browser's back", () => { if (history.state.velvet > 3) history.back(); }],
        ["answers", () => answers.splice(0).forEach((a) => a())],
      ];
      const [name, act] = acts[dice(acts.length)];
      done.push(name);
      act();
      if (dice(3) === 0) await settled();
      if (i < 13 && dice(5) > 0) continue;
      for (let quiet = 0, tries = 0; quiet < 3; tries++) {
        if (tries > 300) throw new Error(`${seed}: still pending after ${done.join(", ")}`);
        await new Promise((next) => setTimeout(next, 4));
        answers.splice(0).forEach((a) => a());
        quiet = r.pending ? 0 : quiet + 1;
      }
      done.push("rest");
      const agree = (): boolean => root.querySelector("h1")?.textContent === names(r.place.href) && here() === `/shop${r.place.href}`;
      // (A button of the browser's that was pressed in the middle of a step may be told of a little later.)
      for (let tries = 0; tries < 100 && !agree(); tries++) await new Promise((next) => setTimeout(next, 5));
      if (!agree()) throw new Error(`${seed}: ${root.querySelector("h1")?.textContent} at ${r.place.href}, the browser at ${here()}, after ${done.join(", ")}`);
    }
    // (All is quiet: it has told the browser nothing that is still to come.)
    end();
  }
  history.replaceState(null, "", "/");
});

test("while an app holds a change, the focus and the scrolling stay where they are; then they go to the new page, once", async (root) => {
  const shows: (() => void)[] = [], seen: string[] = [];
  history.replaceState(null, "", "/shop/");
  // (By the calls: a browser says how long its history is a little later, and a new place may take others' away.)
  let pushes = 0;
  history.pushState = (...all: [unknown, string, (string | URL | null)?]) => { pushes++; History.prototype.pushState.apply(history, all); };
  const end = await shown(component(() => () => <RouterProvider pages={table} base="/shop/" change={(show) => { shows.push(show); }} />), root);
  r.afterEach(({ to, way }) => { seen.push(`${way} ${to.href}`); });
  const one = root.querySelector<HTMLElement>("#one")!;
  one.focus({ preventScroll: true });
  scrollTo(0, 700);
  r.push(auto.to());
  await settled();
  same([shows.length, document.activeElement?.id, scrollY, location.pathname, document.title], [1, "one", 700, "/shop/", "Home"]);
  shows[0]();
  await settled();
  same([document.activeElement?.id, scrollY, location.pathname], ["in", 0, "/shop/auto"]);
  // (The field has `autofocus`, which the browser sees to itself with its next picture where nothing has the focus then.)
  await new Promise((next) => requestAnimationFrame(() => requestAnimationFrame(next)));
  (document.activeElement as HTMLElement).blur();
  shows[0]();
  await settled();
  delete (history as any).pushState;
  same([document.activeElement?.id, pushes, seen], ["", 1, ["push /auto"]]);
  await gone(() => history.back());
  // (The browser has its address already; what is on the screen is the page of before.)
  same([shows.length, location.pathname, root.querySelector("#in") !== null, r.place.href, r.pending], [2, "/shop/", true, "/auto", true]);
  shows[1]();
  await settled();
  same([scrollY, root.querySelector("h1")?.textContent, seen.at(-1), r.pending], [700, "home", "back /", false]);
  scrollTo(0, 300);
  shows[1]();
  await settled();
  same([scrollY, seen.length], [300, 2]);
  end();
  history.replaceState(null, "", "/");
  document.title = "tests";
});
