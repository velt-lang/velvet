# The first hour

From an empty folder to a small whole app: a component, a page that a server writes and a script takes over, pages by their address, functions on the
server that are called with their types, and the same app in a window. Each step is an app by itself that runs. Every piece of code here is a file of `scripts/outside/start/<step>`;
`scripts/outside-test.sh --start` installs each step by version from a registry in a folder of its own, checks every file, runs it, and opens its page
in a browser. `scripts/outside/guide.pl docs/start.md` fails when this page and those files differ.

You need Velt, and a folder. The folder's `package.velt` names what the app uses, and whose tags its JSX has: a page's.

## 1. A component

**`scripts/outside/start/1/package.velt`**
```ts
import type { Package } from "velt/package";

export const pkg: Package = {
  name: "books",
  version: "1.0.0",
  jsx: { importSource: "velvet/web" },
  dependencies: {
    "velvet/web": "^0.1.0",
    "velvet/web/ssr": "^0.1.0",
  },
};
```

A component is a function that is set up once and returns what it shows. `signal` holds a value; whatever reads `pressed.value` is shown anew when it
changes, and nothing else is.

**`scripts/outside/start/1/src/count.velt`**
```tsx
import { component } from "velvet/web";

export const Count = component<{}>(({ signal }) => {
  const pressed = signal(0);
  return () => (
    <button id="count" onClick={() => { pressed.value += 1; }}>
      Pressed {pressed.value} times
    </button>
  );
});
```

A server can write it as it is. This one writes it once and ends:

**`scripts/outside/start/1/src/main.velt`**
```tsx
import { pageText, ServerOut } from "velvet/web/ssr";
import { Count } from "./count";

async function main() {
  const out = new ServerOut(new Request("http://localhost/"), new AbortController().signal);
  console.log(await pageText((to) => Count({}, to), out));
}
```

`velt install`, then `velt run src/main.velt` prints `<button id="count">Pressed 0 times</button>`. Nothing is pressed yet: a server writes, and a page
lives.

## 2. A page that a server writes, and a script takes over

The app is one component. It is the same for the server and for the page.

**`scripts/outside/start/2/src/app.velt`**
```tsx
import { component } from "velvet/web";
import { Count } from "./count";

export const App = component<{}>(() => () => (
  <main>
    <h1>Books</h1>
    <Count />
  </main>
));
```

The server answers every address with the page: a document around the app (`<!--app-->` is where it goes), and the script that makes it alive. Velt's own
web server is a package, `velt/net/http/server`, and stands in `package.velt` beside Velvet's.
(Until it is in Velt's registry, with Velt 0.7.0, that line names it in Velt's repository at the compiler's own commit: `{ git: "https://github.com/velt-lang/velt", rev: "<the commit>", path: "packages/http-server" }`. The trial publishes it to its own registry and installs it by version.)

**`scripts/outside/start/2/src/server.velt`**
```tsx
import { readFile } from "velt/fs";
import { serve } from "velt/net/http/server";
import { pageResponse, ServerOut } from "velvet/web/ssr";
import type { Shell } from "velvet/web/ssr";
import { App } from "./app";

const shell: Shell = {
  html: '<!doctype html><title>Books</title><body><div id="app"><!--app--></div><script src="/page.js" defer></script></body>',
};

async function answer(request: Request): Promise<Response> {
  if (new URL(request.url).pathname === "/page.js") {
    return new Response(await readFile("page.js"), { headers: { "content-type": "text/javascript" } });
  }
  const out = new ServerOut(request, request.signal);
  return await pageResponse((to) => App({}, to), out, shell);
}

async function main() {
  const server = await serve({ port: 3000 }, (request) => answer(request));
  console.log(`books: http://127.0.0.1:${server.port}`);
}
```

`velt run src/server.velt`, and `http://127.0.0.1:3000` shows the heading and the button, written by the server, readable without any script.

The page's script is made from the same `src/app.velt`. When it has loaded, it takes over what the server wrote: no element is made anew, and a press
counts. The command that builds it comes with Velt's next compiler and is named here then; until then the trial builds it with a stand-in out of this
repository. The script tag says `defer`: what the server knows for the page is written after it, and has to be there first.

How it looks is an ordinary stylesheet: a `.css` file beside the app, named in the document's head (`<link rel="stylesheet" href="/books.css">`) and
handed out by the server as the script is, with `text/css`. No bundler and no plugin has a part in it; `apps/shelf/public/shelf.css` is one to read.

## 3. Pages by their address

An address is a `route`. A `page` gives it a component, a `layout` stands around pages and stays when one goes from one to the other, and a `Link` leads
to a route, with its parameters checked: `book.to({ id })` can't forget the `id`.

**`scripts/outside/start/3/src/pages.velt`**
```tsx
import { component } from "velvet/web";
import { layout, page, pages, route } from "velvet/router";
import type { LayoutProps, PageProps } from "velvet/router";
import { Link } from "velvet/web/router";
import { Count } from "./count";

export const home = route("/");
export const book = route("/books/:id");

const titles = ["Kindred", "Emma"];

const Frame = component<LayoutProps>(({ slots }) => () => (
  <main>
    <nav>
      <Link id="home" to={home.to()}>All books</Link>
    </nav>
    {slots.default?.()}
    <Count />
  </main>
));

const Home = component<PageProps<typeof home>>(() => () => (
  <ul id="books">
    {titles.map((title, at) => (
      <li key={title}>
        <Link to={book.to({ id: `${at + 1}` })}>{title}</Link>
      </li>
    ))}
  </ul>
));

const One = component<PageProps<typeof book>>(({ props }) => () => (
  <h1 id="title">{titles[Number(props.params.id) - 1] ?? "No such book"}</h1>
));

export const all = pages([
  layout(Frame, [page(home, Home, { title: "Books" }), page(book, One, { title: "A book" })]),
]);
```

The app is the table of pages. `velvet/router` and `velvet/web/router` are two more lines in `package.velt`.

**`scripts/outside/start/3/src/app.velt`**
```tsx
import { component } from "velvet/web";
import { RouterProvider } from "velvet/web/router";
import { all } from "./pages";

export const App = component<{}>(() => () => <RouterProvider pages={all} />);
```

The server is the one of step 2, with an empty `<title></title>` in its document: each page says its own. It writes the page of whatever address is asked
for, `/books/2` too, so a link works before the script is there, and a reader who keeps an address gets that page. With the script, a press on a link
changes the page without a new document: the count in the layout stays what it was.

## 4. Functions on the server

What the app keeps is on the server. A page calls it by a function with its types. One file has a line for each function, for everybody; the text in
quotes is its address.

**`scripts/outside/start/4/src/books.velt`**
```tsx
import { serverFn } from "velvet/rpc";

export type Book = { id: number; title: string };

export const books = {
  all: serverFn<void, Book[]>("books/all"),
  one: serverFn<number, Book>("books/one"),
  add: serverFn<{ title: string }, Book>("books/add"),
};
```

The answers are in a file that only the server's program has. Who may call is said first, and can't be left out: here `everyone`. What is sent is of its
type, or the function doesn't run. An error that is meant for the caller is thrown as a `ServerFnError`; of any other the caller learns nothing.
`invalidates` names what is another now.

**`scripts/outside/start/4/src/answers.velt`**
```tsx
import { handle, handlers, ServerFnError } from "velvet/rpc/server";
import { everyone } from "velvet/session";
import { books } from "./books";
import type { Book } from "./books";

class Shelf {
  titles: string[] = ["Kindred"];
}

// Requests come on several threads: what they share lies behind a lock.
const shelf = shared(new Mutex<Shelf>(new Shelf()));

/** A book's number is its place on the shelf. */
async function all(): Promise<Book[]> {
  const titles = shelf.with((s): string[] => [...s.titles]);
  return titles.map((title, at) => ({ id: at + 1, title }));
}

export const bookAnswers = handlers(books, {
  all: handle(books.all, { authorize: everyone, handler: () => all() }),
  one: handle(books.one, {
    authorize: everyone,
    handler: async ({ input }) => {
      const found = (await all()).find((book) => book.id === input);
      if (found === undefined) {
        throw new ServerFnError(404, "We have no such book.");
      }
      return found;
    },
  }),
  add: handle(books.add, {
    authorize: everyone,
    handler: async ({ input }) => {
      const id = shelf.with((s): number => s.titles.push(input.title));
      return { id, title: input.title };
    },
    invalidates: () => ["books"],
  }),
});
```

(Requests come on several threads, so what they share lies behind a lock. Keep texts and numbers behind it and make the objects outside, as `all` does.)

A component asks with `useData`, under a key. On the server the function runs right there while the page is written, and its answer goes along with the
page, so the script doesn't ask again. A press on the button calls the server over the network; the function names `"books"`, and the list, which is
shown under that key, asks anew by itself.

**`scripts/outside/start/4/src/pages.velt`**
```tsx
const Home = component<PageProps<typeof home>>(({ useData }) => {
  const all = useData("books", () => books.all());
  return () => (
    <section>
      <ul id="books">
        {(all.value ?? []).map((one) => (
          <li key={one.id}>
            <Link to={book.to({ id: `${one.id}` })}>{one.title}</Link>
          </li>
        ))}
      </ul>
      <button id="add" onClick={async () => { await books.add({ title: "Emma" }); }}>Add Emma</button>
    </section>
  );
});

const One = component<PageProps<typeof book>>(({ props, useData }) => {
  const id = Number(props.params.id);
  const found = useData(["book", id], () => books.one(id));
  return () => <h1 id="title">{found.value?.title ?? "…"}</h1>;
});
```

The server gives each request to the functions first, and writes its pages inside of them. `known` is the address by which the server is known outside:
say it on every server that others reach.

**`scripts/outside/start/4/src/server.velt`**
```tsx
const KNOWN = "http://127.0.0.1:3000";
const app = createServerApp({ functions: bookAnswers, known: KNOWN });
```

**`scripts/outside/start/4/src/server.velt`**
```tsx
async function answer(request: Request): Promise<Response> {
  const called = await app.answer(request);
  if (called !== null) {
    return called;
  }
  if (new URL(request.url).pathname === "/page.js") {
    return new Response(await readFile("page.js"), { headers: { "content-type": "text/javascript" } });
  }
  const out = new ServerOut(request, request.signal);
  return await app.within(out, () => pageResponse((to) => App({}, to), out, shell));
}
```

`packages/rpc/README.md` has the rest: what happens to a call in which order, errors, what a server has to be told, sessions, and tests without a network.

## 7. The same app in a window

A page has HTML's tags and a window has its own (`<view>`, `<text>`), so a component that writes a tag belongs to one of them. What an app shares
between the two is what has no tag: its state, what it works out, and the file of the server's functions. Here the counter's state moves into a
component of its own, on `velvet/core`. It takes the button from whoever uses it, as a function.

**`scripts/outside/start/7/src/counting.velt`**
```tsx
/** @jsxImportSource velvet/core */
import { component, type Child } from "velvet/core";

type Props = { button: (words: string, press: () => void) => Child };

export const Counting = component<Props>(({ props, signal }) => {
  const pressed = signal(0);
  return () => (
    <>{props.button(`Pressed ${pressed.value} times`, () => { pressed.value += 1; })}</>
  );
});
```

The page gives it HTML's button, and is what it was:

**`scripts/outside/start/7/src/count.velt`**
```tsx
import { component } from "velvet/web";
import { Counting } from "./counting";

export const Count = component<{}>(() => () => (
  <Counting button={(words, press) => <button id="count" onClick={() => { press(); }}>{words}</button>} />
));
```

The window gives it its own:

**`scripts/outside/start/7/src/shelf.velt`**
```tsx
/** @jsxImportSource velvet/native */
import { component } from "velvet/native";
import { Counting } from "./counting";

export const Shelf = component<{}>(() => () => (
  <view style={{ padding: 24.0, gap: 12.0 }}>
    <text>Books</text>
    <Counting
      button={(words, press) => (
        <view role="button" onPress={() => { press(); }}>
          <text>{words}</text>
        </view>
      )}
    />
  </view>
));
```

**`scripts/outside/start/7/src/window.velt`**
```tsx
/** @jsxImportSource velvet/native */
import { run } from "velvet/native";
import { Shelf } from "./shelf";

async function main() {
  await run({ title: "Books", width: 420.0, height: 240.0 }, () => <Shelf />);
}
```

`package.velt` names `velvet/core` and `velvet/native` now, and says which packages may bring a library of the system along (`allowNative`).
`velt run src/window.velt` opens the window; `velt run src/server.velt` is the page, as before. One folder, two programs, and the counter written once.

What a window can't do yet: call the server. `books.all()` is the same line for a window, which says once where its server is (`connectTo` of
`velvet/rpc/connect`); that waits for Velt's next compiler, and this step gets its list then.

## What comes

These steps are written when their pieces are in, each as a folder that runs:

5. **A form with one set of rules:** the same function checks what is typed in the page and what arrives at the server, and the form works before the
   script is there.
6. **Signing in,** with `velvet/session`: a signed cookie, and functions that only somebody who is signed in may call.
