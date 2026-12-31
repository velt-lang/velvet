// Common app: two pages in a layout that stays standing when the page changes. (Which page is shown is a store here, with a list of the addresses one
// was at; velvet/router takes its place as soon as its types are there. That one makes the new page while the old one stands; a page given up before it was
// shown ends with its cleanups and onUnmounted, and onMounted never runs for it.)

import { component, defineInjectable } from "velvet";
import type { Define, Signal } from "velvet";
import { say } from "./said";

class Router {
  readonly #all: Signal<string[]>;

  constructor(all: Signal<string[]>) {
    this.#all = all;
  }
  get at(): string {
    const all = this.#all.value;
    return all[all.length - 1];
  }
  go(to: string): void {
    if (to !== this.at) {
      this.#all.value = [...this.#all.value, to];
    }
  }
  back(): void {
    if (this.#all.value.length > 1) {
      this.#all.value = this.#all.value.slice(0, -1);
    }
  }
}
const router = defineInjectable<Router>("router", ({ signal }) => new Router(signal<string[]>(["/books"])));

const Link = component<{ id: string; to: string } & Define.Slot<"default">>(({ props, slots, inject }) => {
  const r = inject(router);
  return () => (
    <a id={props.id} href={props.to} class={r.at === props.to ? "here" : ""} onClick={(e) => { e.preventDefault(); r.go(props.to); }}>
      {slots.default?.()}
    </a>
  );
});

const Layout = component<Define.Slot<"default">>(({ slots, signal, onUnmounted }) => {
  const opened = signal(0);
  say("layout");
  onUnmounted(() => say("layout gone"));
  return () => (
    <div id="layout">
      <Link id="to-books" to="/books">Books</Link>
      <Link id="to-book" to="/books/7">Seven</Link>
      <button id="open" onClick={() => { opened.value += 1; }}>{opened.value}</button>
      <section id="page">{slots.default?.()}</section>
    </div>
  );
});

const Books = component(({ onUnmounted }) => {
  say("books");
  onUnmounted(() => say("books gone"));
  return () => <h1>All books</h1>;
});

const Book = component<{ id: string }>(({ props, onUnmounted }) => {
  say(`book ${props.id}`);
  onUnmounted(() => say("book gone"));
  return () => <h1>Book {props.id}</h1>;
});

export const App = component(({ inject }) => {
  const r = inject(router);
  return () => (
    <main>
      <Layout>
        {r.at === "/books" ? <Books /> : r.at.startsWith("/books/") ? <Book key={r.at} id={r.at.slice(7)} /> : <h1>Not found</h1>}
      </Layout>
      <button id="back" onClick={() => r.back()}>Back</button>
      <button id="eight" onClick={() => r.go("/books/8")}>Eight</button>
      <button id="nowhere" onClick={() => r.go("/nowhere")}>Nowhere</button>
    </main>
  );
});
