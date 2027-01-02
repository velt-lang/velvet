# The first hour

From an empty folder to a small whole app: a component, a page that a server writes and a script takes over, pages by their address, functions on the
server that are called with their types, and the same app in a window. Each step is an app by itself that runs. Every piece of code here is a file of `scripts/outside/start/<step>`;
`scripts/outside-test.sh --start` installs each step by version from a registry in a folder of its own, checks every file, runs it, and opens its page
in a browser. `scripts/outside/guide.pl docs/start.md` fails when this page and those files differ.

You need Velt (https://github.com/velt-lang/velt says how it is installed; `velt --version` says which one you have) and an empty folder. Three things
to know before the first step:

- **Where a file goes.** A block's heading names the file in this repository. In your folder it is what follows the step's number:
  `scripts/outside/start/1/src/count.velt` is `src/count.velt`.
- **Each step goes on in the folder of the one before.** A file that a step doesn't show is as it was. Where a block shows a part of a file, the text
  before it says so, and the whole file is in the step's folder here.
- **Until Velvet's packages are in Velt's registry** (with Velt 0.7.0), `velt install` finds them only where somebody has published them: the trial
  above does that for itself, in a checkout of this repository. That is how the steps run today.

The folder's `package.velt` names what the app uses, each with the versions it takes, and whose tags its JSX has (`jsx`): here HTML's, a page's.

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

A component is a function that is set up once and returns what it shows, as a function: the outer one runs once, the inner one whenever something it
read has changed. The outer one is handed what a component may use, of which this one takes `signal`. `signal` holds a value; whatever reads
`pressed.value` is shown anew when it changes, and nothing else is. Between `<` and `>` stands the type of the component's props: this one has none.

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

A server can write it as it is. This one writes it once and ends. Velt runs a program's `main` by itself. A page is always written for a request, which
says who asks and for what, and a `ServerOut` is that request's page while it is written; here a request is made up. A component is called with its props
and where it is written to:

**`scripts/outside/start/1/src/main.velt`**
```tsx
import { pageText, ServerOut } from "velvet/web/ssr";
import { Count } from "./count";

async function main() {
  const out = new ServerOut(new Request("http://localhost/"), new AbortController().signal);
  console.log(await pageText((to) => Count({}, to), out));
}
```

In the folder run `velt install`, then `velt run src/main.velt`. It prints `<button id="count">Pressed 0 times</button>`. Nothing is pressed yet: a server writes, and a page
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

Velt's own web server is a package, one more line in `package.velt`:

**`scripts/outside/start/2/package.velt`**
```ts
  dependencies: {
    "velvet/web": "^0.1.0",
    "velvet/web/ssr": "^0.1.0",
    "velt/net/http/server": "^0.1.0",
  },
```

Then `velt install` again, as each time when `package.velt` has changed. (Until the server is in Velt's registry, with Velt 0.7.0, its line names it in Velt's
repository at the compiler's own commit: `{ git: "https://github.com/velt-lang/velt", rev: "<the commit>", path: "packages/http-server" }`. The trial
publishes it to its own registry and installs it by version, as it stands here.)

The server answers every address with the page: a document around the app (`<!--app-->` is where it goes), and the script that makes it alive.
`src/main.velt` has done its work, and goes.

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

`velt run src/server.velt`, and `http://127.0.0.1:3000` shows the heading and the button, written by the server, readable without any script. The program
runs until it is stopped (Ctrl+C). `page.js` is read from the folder the program is started in; while there is none, the page still shows and the button
counts nothing.

The page's script is made from the same `src/app.velt`. When it has loaded, it takes over what the server wrote: no element is made anew, and a press
counts. The command that builds it comes with Velt's next compiler and is named here then; until then the trial builds it with a stand-in out of this
repository, so outside of a checkout the steps up to 4 show what the server writes, and not yet a page that lives. The script tag says `defer`: what the server knows for the page is written after it, and has to be there first.

How it looks is an ordinary stylesheet: a `.css` file beside the app, named in the document's head (`<link rel="stylesheet" href="/books.css">`) and
handed out by the server as the script is, with `text/css`. No bundler and no plugin has a part in it; `apps/shelf/public/shelf.css` is one to read.

## 3. Pages by their address

Two more packages:

**`scripts/outside/start/3/package.velt`**
```ts
  dependencies: {
    "velvet/web": "^0.1.0",
    "velvet/web/ssr": "^0.1.0",
    "velvet/router": "^0.1.0",
    "velvet/web/router": "^0.1.0",
    "velt/net/http/server": "^0.1.0",
  },
```

`velt install`.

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

The app is the table of pages. (`slots.default` is what stands inside the layout: the page. `key` says which row is which when the list changes.)

**`scripts/outside/start/3/src/app.velt`**
```tsx
import { component } from "velvet/web";
import { RouterProvider } from "velvet/web/router";
import { all } from "./pages";

export const App = component<{}>(() => () => <RouterProvider pages={all} />);
```

The server is the one of step 2, with an empty `<title></title>` in its document, as each page says its own. This part of it changes:

**`scripts/outside/start/3/src/server.velt`**
```tsx
const shell: Shell = {
  html: '<!doctype html><title></title><body><div id="app"><!--app--></div><script src="/page.js" defer></script></body>',
};
```

It writes the page of whatever address is asked
for, `/books/2` too, so a link works before the script is there, and a reader who keeps an address gets that page. With the script, a press on a link
changes the page without a new document: the count in the layout stays what it was.

## 4. Functions on the server

What the app keeps is on the server. A page calls it by a function with its types. Two more packages:

**`scripts/outside/start/4/package.velt`**
```ts
  dependencies: {
    "velvet/web": "^0.1.0",
    "velvet/web/ssr": "^0.1.0",
    "velvet/router": "^0.1.0",
    "velvet/web/router": "^0.1.0",
    "velvet/rpc": "^0.1.0",
    "velvet/session": "^0.1.0",
    "velt/net/http/server": "^0.1.0",
  },
```

`velt install`.

One file has a line for each function, for everybody: between `<` and `>` what is sent and what comes back, and the text in quotes is its address.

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
`invalidates` names what is no longer what it was: whoever shows something under that key asks for it again. (`shared` and `Mutex` are Velt's own and
need no import.)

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
shown under that key, asks anew by itself. Until an answer is there, `.value` is `undefined`. In `src/pages.velt` two components change, and the list
`titles` goes. This is its beginning now:

**`scripts/outside/start/4/src/pages.velt`**
```tsx
import { component } from "velvet/web";
import { layout, page, pages, route } from "velvet/router";
import type { LayoutProps, PageProps } from "velvet/router";
import { Link } from "velvet/web/router";
import { books } from "./books";
import { Count } from "./count";

export const home = route("/");
export const book = route("/books/:id");
```

And these are the two:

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
say it on every server that others reach. All of `src/server.velt` but its `shell`, from the top:

**`scripts/outside/start/4/src/server.velt`**
```tsx
import { readFile } from "velt/fs";
import { serve } from "velt/net/http/server";
import { createServerApp } from "velvet/rpc/server";
import { pageResponse, ServerOut } from "velvet/web/ssr";
import type { Shell } from "velvet/web/ssr";
import { bookAnswers } from "./answers";
import { App } from "./app";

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

async function main() {
  const server = await serve({ port: 3000 }, (request) => answer(request));
  console.log(`books: ${KNOWN} (port ${server.port})`);
}
```

`packages/rpc/README.md` has the rest: what happens to a call in which order, errors, what a server has to be told, sessions, and tests without a network.

## 5. The same app in a window

A page has HTML's tags and a window has its own (`<view>`, `<text>`), so a component that writes a tag belongs to one of them. What an app shares
between the two is what has no tag: its state, what it works out, and the file of the server's functions. Here the counter's state moves into a
component of its own, on `velvet/core`. It takes the button from whoever uses it, as a function. The comment on a file's first line says whose tags
the JSX of that one file has, where it isn't the folder's own.

**`scripts/outside/start/5/src/counting.velt`**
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

**`scripts/outside/start/5/src/count.velt`**
```tsx
import { component } from "velvet/web";
import { Counting } from "./counting";

export const Count = component<{}>(() => () => (
  <Counting button={(words, press) => <button id="count" onClick={() => { press(); }}>{words}</button>} />
));
```

The window gives it its own:

**`scripts/outside/start/5/src/shelf.velt`**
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

**`scripts/outside/start/5/src/window.velt`**
```tsx
/** @jsxImportSource velvet/native */
import { run } from "velvet/native";
import { Shelf } from "./shelf";

async function main() {
  await run({ title: "Books", width: 420.0, height: 240.0 }, () => <Shelf />);
}
```

`package.velt` names `velvet/core` and `velvet/native` now, and says which packages may bring a library of the system along. All of it:

**`scripts/outside/start/5/package.velt`**
```ts
import type { Package } from "velt/package";

export const pkg: Package = {
  name: "books",
  version: "1.0.0",
  jsx: { importSource: "velvet/web" },
  allowNative: ["velvet/gpu", "velvet/platform", "velvet/text"],
  dependencies: {
    "velvet/core": "^0.1.0",
    "velvet/web": "^0.1.0",
    "velvet/web/ssr": "^0.1.0",
    "velvet/router": "^0.1.0",
    "velvet/web/router": "^0.1.0",
    "velvet/rpc": "^0.1.0",
    "velvet/session": "^0.1.0",
    "velvet/native": "^0.1.0",
    "velt/net/http/server": "^0.1.0",
  },
};
```

`velt install`. A window's sizes are numbers with a point (`24.0`): Velt tells whole numbers from
others. The graphics library comes ready built with Velvet's packages from Velt's registry. Where the packages are published from a checkout, as the trial does,
the first build makes it here, which takes Rust and some minutes, once (`docs/wgpu-native.md`).
`velt run src/window.velt` opens the window; `velt run src/server.velt` is the page, as before. One folder, two programs, and the counter written once.
[An app in a window](window.md) goes on from here: pages, a form, a server, a test, and the app packed.

**Larger text, and zoom.** A window follows the size of text that somebody set in their system, by itself and while it runs: say a row's `minHeight` and
not its `height`, and it grows with its words. Where a text or a part of an app can't grow so far, `textSizeMost` bounds it, as a factor, and the lowest
around a text counts: in a style, `<view style={{ textSizeMost: 1.5 }}>`, for elements of one's own, and at the kit's provider, `<ThemeProvider
textSizeMost={1.5}>`, for its controls too, which grow to twice their size when nobody says it. Zoom is another thing, and the app's: `<Scale zoom={1.25}>`
makes all of a window larger, as a browser does, and `zoomKeys` gives it the keys for that.

What this window doesn't do: call the server. `books.all()` is the same line for a window, which says once where its server is (`connectTo` of
`velvet/rpc/connect`). [`apps/shelf-window`](../apps/shelf-window) is an app that does: it signs in, lists and lends over the server of its page.

## Where it goes on

[A whole app](full-stack.md) begins where step 4 ended: a form whose rules are written once and that works before the script is there, a store that a
test asks, signing in, and things that only their owner may take away.

## To another machine

`velt pack web` makes one archive for a machine with Linux of an app whose server writes its pages: the program, its files, the licences, and
`START.txt`, which says what the server has to be given there. The command comes with Velt's next compiler, as the one that builds a page's script does;
it needs `velvet/app` under `devDependencies`, and an `app.config.velt` beside `package.velt` with a title and an id. `apps/shelf` has both, and its
README.md says how it is packed until then.

**A file in `public/` can be read by everybody.** What is the server's alone goes into `assets/`: nobody is handed a file from there unless the program
does it. Both folders lie beside `package.velt`, and nothing else beside it goes along: no `.env`, no database, no folder of data. A key, a password or a
database's address is read by the server from its environment as it starts; `web.environment` in `app.config.velt` names each of them, in words and never with its
value, and `START.txt` is made of that.

Later: pages that are written once, while packing, and need no server.

## What only you have while you work on it

Tools, a panel of figures, a level that changes with its file: an app needs them while it is made, and nobody else should get them. They stand in a file of their own,
beside one that has nothing, and a line `imports` in `package.velt` says which is taken: `"#extras": { development: "./src/with-tools.velt", default:
"./src/no-tools.velt" }` ([`apps/game/package.velt`](../apps/game/package.velt) has it whole).

The app writes `import { extras } from "#extras";`. Both files export the same names with the same types. `velt dev`, `velt run`, `velt test`, `velt check` and a plain
`velt build` take the first, `velt build --release` and `velt pack` the second, and then nothing of the tools is in the program. So **give away only what was built with
`--release`**. `velt check` reads the first file alone: make a release now and then to hear of the other.
