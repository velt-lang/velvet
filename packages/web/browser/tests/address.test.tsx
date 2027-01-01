// web: velvet/web/router in a page, with the browser's own history: links, back and forward, the title, the focus and how far the page is scrolled.

import { component, hydrate } from "velvet/core";
import { layout, type LayoutProps, page, type PageProps, pages, route, Router, router, text } from "velvet/router";
import { Link, RouterProvider } from "velvet/web/router";
import { html, press, same, settled, shown, test } from "./kit";

const home = route("/"), book = route("/books/:id", { query: { q: text() } }), form = route("/form"), auto = route("/auto"), shut = route("/shut");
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
});

test("what a click asks of the browser the browser does", async (root) => {
  const end = await at("/shop/", root);
  const taken: boolean[] = [], look = (e: Event): void => { taken.push(e.defaultPrevented); e.preventDefault(); };
  root.addEventListener("click", look);
  const one = root.querySelector("#one")!, click = (more: MouseEventInit): void => { one.dispatchEvent(new MouseEvent("click", { bubbles: true, cancelable: true, ...more })); };
  for (const more of [{ ctrlKey: true }, { metaKey: true }, { shiftKey: true }, { altKey: true }, { button: 1 }]) click(more);
  await settled();
  same([taken, here()], [[false, false, false, false, false], "/shop/"]);
  click({});
  await settled();
  same([taken.at(-1), here()], [true, "/shop/books/1"]);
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
  hydrate(App, root);
  await settled();
  same([html(root) === written, root.querySelector("#one") === a, asked, r.pending], [true, true, [], false]);
  press(root, "#one");
  await settled();
  same([seen(root), document.title], ["book 1", "Book 1"]);
  history.replaceState(null, "", "/");
});
