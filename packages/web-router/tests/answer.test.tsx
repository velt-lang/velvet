// velvet/web/router on a server: what the answer to an address is: its status, where to instead, its title, and the page in its layouts.

import { describe, expect, it } from "velt/test";
import { defineInjectable } from "velvet/core";
import type { StoreContext } from "velvet/core";
import { layout, LayoutProps, moved, number, page, PageProps, pages, Place, route, router, RouterView, text } from "velvet/router";
import { component, Html } from "velvet/web";
import { component as serverComponent, pageResponse, ServerOut } from "velvet/web/ssr";
import type { Shell } from "velvet/web/ssr";
import { Link, RouterProvider } from "../src/lib";
import { RouterProvider as ServerProvider } from "../src/ssr";

const SHELL: Shell = { html: "<!doctype html><title></title><body><!--app--></body>" };
const home = route("/");
const book = route("/books/:id", { query: { page: number(1), next: text() } });
const old = route("/old/:id");
const account = route("/account");
const asks = route("/asks/:how");
const late = route("/late/:id");

/** What a request may not see of another: who it is from, and how often its guard asked. */
class Who {
  name: string = "";
  asked: number = 0;
}
const who = defineInjectable<Who>("who", () => new Who());

/** Answers when the test says so, by key. */
const open: Map<string, () => void> = new Map<string, () => void>();
function wait(key: string): Promise<void> {
  return new Promise<void>((done) => {
    open.set(key, () => done());
  });
}
async function answer(key: string): Promise<void> {
  const until = performance.now() + 2000.0;
  while (!open.has(key) && performance.now() < until) {
    await sleep(1);
  }
  open.get(key)!();
  open.delete(key);
}

const Shell_ = component<LayoutProps>(({ slots }) => () => (
  <main>
    <nav><Link to={home.to()} within class="a">Home</Link><Link to={book.to({ id: "7" }, { page: 2 })} id="seven">Seven</Link></nav>
    {slots.default?.()}
  </main>
));
const Book = component<PageProps<typeof book>>(({ props, inject, useData }) => {
  const r = inject(router);
  const { id } = props.params;
  const found = useData(() => ["book", id], async () => {
    await sleep(1);
    return id === "none" ? "" : `Book <${id}>`;
  });
  return () => {
    const title = found.value ?? "";
    if (title === "") {
      return <>{r.missing()}</>;
    }
    r.title = title;
    return <h1>{title} {props.query.page}</h1>;
  };
});
const Late = component<PageProps<typeof late>>(({ props, inject, useData }) => {
  const r = inject(router);
  const found = useData("late", async () => {
    await sleep(2);
    return props.params.id;
  }, { late: true });
  return () => found.match({
    pending: () => <i>waits</i>,
    ready: (id) => (id === "none" ? <b>{r.missing()}</b> : <b>{r.redirect(home.to())}gone</b>),
  });
});
const Account = component(({ inject }) => {
  const me = inject(who);
  return () => <p>{me.name} {me.asked}</p>;
});
const Said = component<PageProps<typeof asks>>(({ props }) => () => <p>in {props.params.how}</p>);
const Nowhere = component(() => () => <h1>nowhere</h1>);

async function guard(how: string, { inject }: StoreContext): Promise<Place | "missing" | null> {
  await wait(how);
  const me = inject(who);
  me.name = how;
  me.asked += 1;
  if (how === "throws") {
    throw new Error("no connection");
  }
  return how === "sends" ? book.to({ id: "7" }, { next: "/asks/sends?a=1" }) : how === "hides" ? "missing" : null;
}

const all = pages<Html>([
  layout(Shell_, [
    page(home, component(() => () => <h1>home</h1>), { title: "Home & hearth" }),
    page(book, Book, { title: "A book" }),
    page(late, Late, { title: "Late" }),
    page(account, Account, { beforeEnter: (_, stores) => guard("account", stores) }),
    page(asks, Said, { title: ({ params }) => params.how, beforeEnter: ({ params }, stores) => guard(params.how, stores) }),
    moved(old, ({ params }) => book.to({ id: params.id })),
  ]),
], { missing: Nowhere });

const App = component(() => () => <RouterProvider pages={all} base="/shop/" />);

type Answer = { status: number; to: string | null; html: string; title: string };
async function asked(path: string, app: (props: {}, out: ServerOut) => void): Promise<Answer> {
  const errors: string[] = [];
  const out = new ServerOut(new Request(`http://x.example${path}`), new AbortController().signal);
  const r = await pageResponse((out) => app({}, out), out, SHELL, (e) => errors.push(e.message));
  const whole = await r.text();
  const [from, to] = [whole.indexOf("<title>") + 7, whole.indexOf("</title>")];
  const body = whole.indexOf("<body>");
  return {
    status: r.status,
    to: r.headers.get("location"),
    title: from < 7 ? "" : whole.slice(from, to),
    html: errors.length > 0 ? `error: ${errors.join()}` : body < 0 ? whole : whole.slice(body + 6, whole.indexOf("<script>")),
  };
}
const get = (path: string): Promise<Answer> => asked(path, (props, out) => App(props, out));
const NAV = "<nav><a href=\"/shop/\" class=\"a\" aria-current=\"page\">Home</a><a href=\"/shop/books/7?page=2\" id=\"seven\">Seven</a></nav>";

describe("an address", () => {
  it("has its page in its layouts, with the links as the app lies, and its title", async () => {
    const a = await get("/shop");
    expect(`${a.status} ${a.title} ${a.html}`).toBe(`200 Home &amp; hearth <main>${NAV}<h1>home</h1></main>`);
  });

  it("the title that a page learns from its data is the answer's", async () => {
    const a = await get("/shop/books/7?page=3");
    expect(`${a.status} ${a.title}`).toBe("200 Book &lt;7&gt;");
    expect(a.html).toContain("<a href=\"/shop/books/7?page=2\" id=\"seven\" aria-current=\"page\">");
    expect(a.html).toContain("<h1>Book &lt;7&gt; 3</h1>");
  });

  it("nobody has it: 404, and what the table shows then; so for one outside of the app's folder", async () => {
    for (const path of ["/shop/nowhere", "/shop/books/%zz", "/books/7", "/shopping", "/"]) {
      const a = await get(path);
      expect(`${path} ${a.status} ${a.html}`).toBe(`${path} 404 <h1>nowhere</h1>`);
    }
  });

  it("the page finds out that there is no such thing: 404 in its layout", async () => {
    const a = await get("/shop/books/none");
    expect(`${a.status} ${a.html.endsWith("<h1>nowhere</h1></main>")}`).toBe("404 true");
  });

  it("is another one for good: 308, also where only its slashes are others", async () => {
    const a = await get("/shop/old/7");
    expect(`${a.status} ${a.to} ${a.html}`).toBe("308 /shop/books/7 ");
    const b = await get("/shop/books//7/?page=2");
    expect(`${b.status} ${b.to}`).toBe("308 /shop/books/7?page=2");
  });

  it("status and title are too late in a late part, and nothing breaks for it", async () => {
    for (const id of ["none", "moves"]) {
      const a = await get(`/shop/late/${id}`);
      expect(`${a.status} ${a.to} ${a.title}`).toBe("200 null Late");
      expect(a.html).toContain("<i>waits</i>");
    }
  });
});

describe("a guard", () => {
  it("is waited for before anything is written; then the page is, and its script hears that nobody need be asked again", async () => {
    const answers = get("/shop/asks/yes");
    await answer("yes");
    const a = await answers;
    expect(`${a.status} ${a.title}`).toBe("200 yes");
    expect(a.html).toContain("<p>in yes</p></main>");
  });

  it("sends elsewhere: 303, and no page", async () => {
    const answers = get("/shop/asks/sends");
    await answer("sends");
    const a = await answers;
    expect(`${a.status} ${a.to} ${a.html}`).toBe("303 /shop/books/7?next=%2Fasks%2Fsends%3Fa%3D1 ");
  });

  it("says that there is no such page: 404, and the page's script is told", async () => {
    const out = new ServerOut(new Request("http://x.example/shop/asks/hides"), new AbortController().signal);
    const answers = pageResponse((out) => App({}, out), out, SHELL);
    await answer("hides");
    const r = await answers;
    const whole = await r.text();
    expect(`${r.status} ${whole.includes("<body><h1>nowhere</h1>")}`).toBe("404 true");
    expect(whole).toContain("\"velvet/router\":\"missing\"");
  });

  it("fails: for the error scope around, and without one the page can't be made", async () => {
    const answers = get("/shop/asks/throws");
    await answer("throws");
    const a = await answers;
    expect(`${a.status} ${a.html}`).toBe("500 error: no connection");
    const Scoped = component(({ errorScope }) => {
      errorScope({ fallback: (e) => <b>{e.message}</b> });
      return () => <App />;
    });
    const shown = asked("/shop/asks/throws", (props, out) => Scoped(props, out));
    await answer("throws");
    expect((await shown).html).toContain("<b>no connection</b>");
  });

  it("of two requests at once neither sees the other's stores", async () => {
    const one = get("/shop/account");
    await sleep(3);
    const first = open.get("account")!;
    open.delete("account");
    const other = get("/shop/asks/other");
    await answer("other");
    expect((await other).html).toContain("<p>in other</p>");
    first();
    expect((await one).html).toContain("<p>account 1</p>");
  });
});

describe("who stands around the pages", () => {
  it("asks for every page: beforeEach, before the page's own", async () => {
    const Around = component(({ inject }) => {
      const r = inject(router);
      const _ = r.beforeEach(({ to, from, way }) => (to.href === "/" ? book.to({ id: `${way}-${from === null}` }) : null));
      return () => <section><RouterView /></section>;
    });
    const Whole = component(() => () => <RouterProvider pages={all}><Around /></RouterProvider>);
    const a = await asked("/", (props, out) => Whole(props, out));
    expect(`${a.status} ${a.to}`).toBe("303 /books/start-true");
    const b = await asked("/late/x", (props, out) => Whole(props, out));
    expect(`${b.status} ${b.html.startsWith("<section><main>")}`).toBe("200 true");
  });

  it("a server's own table has pages that want the request", async () => {
    const Agent = serverComponent<PageProps<typeof home>>(({ request, response }) => {
      response.headers.set("x-seen", "yes");
      return (out) => out.text(`from ${new URL(request.url).host}`);
    });
    const own = pages<ServerOut>([page(home, Agent, { title: "Own" })]);
    const Whole = serverComponent(() => (out) => ServerProvider({ pages: own }, out));
    const a = await asked("/", (props, out) => Whole(props, out));
    expect(`${a.status} ${a.title} ${a.html}`).toBe("200 Own from x.example");
  });
});
