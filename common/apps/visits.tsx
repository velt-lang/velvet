// Common app: pages by their address, with velvet/router: a layout that stays, a page that loads while the one before still stands, a guard that sends
// elsewhere, a question before one leaves, a load that fails, an address that nobody has, and back.

import { component } from "velvet";
import { layout, moved, page, pages, route, router } from "velvet/router";
import type { LayoutProps, PageProps } from "velvet/router";
import { Link, RouterProvider } from "velvet/web/router";
import { ask } from "./outside";
import { say } from "./said";

const home = route("/visits");
const book = route("/visits/books/:id");
const secret = route("/visits/secret");
const note = route("/visits/note");
const old = route("/visits/old");
const root = route("/");
const lost = route("/:elsewhere/:at");

const Shell = component<LayoutProps>(({ slots, signal, inject, onUnmounted }) => {
  const r = inject(router);
  const opened = signal(0);
  say("shell");
  onUnmounted(() => say("shell gone"));
  return () => (
    <main>
      <p id="links">
        <Link id="to-home" to={home.to()}>Home</Link>
        <Link id="to-book" to={book.to({ id: "7" })}>Seven</Link>
        <Link id="to-nine" to={book.to({ id: "9" })}>Nine</Link>
        <Link id="to-secret" to={secret.to()}>Secret</Link>
        <Link id="to-note" to={note.to()}>Note</Link>
        <Link id="to-lost" to={lost.to({ elsewhere: "nowhere", at: "all" })}>Lost</Link>
      </p>
      <button id="open" onClick={() => { opened.value += 1; }}>{opened.value}</button>
      <button id="back" onClick={() => r.back()}>{r.pending ? "…" : "Back"}</button>
      {slots.default?.()}
    </main>
  );
});

const Home = component(({ onMounted, onUnmounted }) => {
  say("home");
  onMounted(() => say("home mounted"));
  onUnmounted(() => say("home gone"));
  return () => <h1 id="page">Home</h1>;
});

const Book = component<PageProps<typeof book>>(({ props, useData, inject, onMounted, onUnmounted }) => {
  const r = inject(router);
  const { id } = props.params;
  const found = useData(() => `book-${id}`, () => ask(`book-${id}`));
  say(`book ${id}`);
  onMounted(() => say(`book ${id} mounted`));
  onUnmounted(() => say(`book ${id} gone`));
  return () => {
    if (found.error !== null) {
      throw found.error;
    }
    // (Nothing yet, which is seen only when it is tried again, isn't the same as nobody's.)
    const title = found.value ?? "…";
    return <h1 id="page">{title === "" ? r.missing() : title}</h1>;
  };
});

const Note = component(({ signal, inject }) => {
  const r = inject(router);
  const text = signal("");
  r.beforeLeave(() => text.value !== "", async () => (await ask("leave")) === "yes");
  return () => <label id="page">Note<input id="text" model={() => text.value} /></label>;
});

const all = pages([
  layout(Shell, [
    page(home, Home, { title: "Home" }),
    page(book, Book, {
      title: "A book",
      failed: (error, retry) => <p id="page">{error.message}<button id="again" onClick={retry}>Again</button></p>,
    }),
    page(note, Note),
    page(secret, Home, {
      beforeEnter: () => {
        say("no entry");
        return book.to({ id: "8" });
      },
    }),
    moved(old, () => home.to()),
    // (A window begins at "/": there nobody is under "/visits" by an address.)
    moved(root, () => home.to()),
  ]),
], { missing: component(() => () => <i>nobody has it</i>) });

export const App = component(() => () => <RouterProvider pages={all} />);
