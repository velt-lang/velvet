# An app in a window

From an empty folder to an app that one starts by itself: a window, pages with a way back, a form, functions on a server, a test, tabs, a look of its own, and
the app packed. Each step is an app by itself that runs. Every piece of code here is a file of `scripts/outside/window/<step>`; `scripts/outside-test.sh --window` installs
each step by version from a registry in a folder of its own, checks it and runs its tests, and fails when this page and those files differ.

You need Velt (https://github.com/velt-lang/velt says how it is installed) and an empty folder. [The first hour](start.md) is the same for a page in a browser.
What it says of its steps holds here too:

- **Where a file goes.** A block's heading names the file in this repository. In your folder it is what follows the step's number.
- **Each step goes on in the folder of the one before.** A file that a step doesn't show is as it was. Where a block shows a part, the text before it says so.
- **Until Velvet's packages are in Velt's registry**, `velt install` finds them only where somebody has published them. The trial above does that for itself.

## 1. A window

The folder's `package.velt` names what the app uses. `velvet/native` is the window and its tags, `velvet/kit` has buttons and fields with a look.
`allowNative` says which packages may bring a library of the system along.

**`scripts/outside/window/1/package.velt`**
```ts
import type { Package } from "velt/package";

export const pkg: Package = {
  name: "books",
  version: "1.0.0",
  entry: "src/main.velt",
  jsx: { importSource: "velvet/native" },
  allowNative: ["velvet/gpu", "velvet/platform", "velvet/text"],
  dependencies: {
    "velvet/native": "^0.1.0",
    "velvet/kit": "^0.1.0",
  },
};
```

A component is a function that is set up once. It returns a second function, which says what is shown. `signal` holds a value. Whatever reads `read.value`
in that second function is shown anew when it changes.

**`scripts/outside/window/1/src/app.velt`**
```tsx
import { component, LIGHT } from "velvet/native";
import { Button, ThemeProvider } from "velvet/kit";

export const App = component(({ signal }) => {
  const read = signal(0);
  return () => (
    <ThemeProvider theme={LIGHT}>
      <view style={{ padding: 24.0, gap: 12.0, align: "start" }}>
        <text>{`${read.value} books read`}</text>
        <Button onPress={() => { read.value += 1; }}>One more</Button>
      </view>
    </ThemeProvider>
  );
});
```

`ThemeProvider` gives the kit's parts their colours. `<view>` is a box, `<text>` is text. What follows `style` are numbers with a point: Velt tells whole
numbers from others.

**`scripts/outside/window/1/src/main.velt`**
```tsx
import { run } from "velvet/native";
import { App } from "./app";

async function main() {
  await run({ title: "Books", width: 420.0, height: 640.0 }, () => <App />);
}
```

`velt install`, then `velt run`. The first build makes the graphics library too. That takes Rust and some minutes, once ([why](wgpu-native.md)).

![The window of step 1](images/window-1.png)

## 2. Pages, and the way back

An app has several pages, and one goes from one to the next. Each has a place, as on the web. That takes two more packages. In `package.velt`, the packages
are these now:

**`scripts/outside/window/2/package.velt`**
```ts
  dependencies: {
    "velvet/native": "^0.1.0",
    "velvet/kit": "^0.1.0",
    "velvet/router": "^0.1.0",
    "velvet/native/router": "^0.1.0",
  },
```

Then `velt install` again, as each time when `package.velt` has changed.

The places are in a file of their own, as every page may lead to every other. `:id` is a part that differs.

**`scripts/outside/window/2/src/routes.velt`**
```tsx
import { route } from "velvet/router";

export const home = route("/");
export const book = route("/books/:id");
```

What the pages show is a list of books. It is a signal too, outside of all components, so every page sees the same one.

**`scripts/outside/window/2/src/shelf.velt`**
```tsx
import { signal } from "velvet/native";

export type Book = { id: number; title: string; year: number };

export const shelf = signal<Book[]>([
  { id: 1, title: "Kindred", year: 1979 },
  { id: 2, title: "Emma", year: 1815 },
]);
```

Now the pages, in one file, from its top to its end:

- `Frame` stands around all of them. `Screens` is a bar with the page's title, and a button that leads back where there is something to go back to.
- `Home` is the list. A `Link` leads to a place, here to one book's.
- `One` is a book's page. It is told its `id`.
- `Screen` is what each page has its content in. It scrolls where that is too long.
- `all` is the table. It says which page is at which place, and what it is called.

**`scripts/outside/window/2/src/pages.velt`**
```tsx
import { component } from "velvet/native";
import { Link } from "velvet/native/router";
import { Screen, Screens } from "velvet/kit/screens";
import { layout, page, pages } from "velvet/router";
import type { LayoutProps, PageProps } from "velvet/router";
import { book, home } from "./routes";
import { shelf } from "./shelf";

/** What stands around every page: a bar with its title, and the way back. */
const Frame = component<LayoutProps>(({ slots }) => () => <Screens>{slots.default?.()}</Screens>);

const Home = component(() => () => (
  <Screen style={{ padding: 8.0 }}>
    {shelf.value.map((one) => (
      <Link key={one.id} to={book.to({ id: `${one.id}` })}>
        <view style={{ padding: 12.0 }}>
          <text>{one.title}</text>
        </view>
      </Link>
    ))}
  </Screen>
));

const One = component<PageProps<typeof book>>(({ props }) => () => {
  const found = shelf.value.find((one) => `${one.id}` === props.params.id);
  return (
    <Screen style={{ padding: 20.0 }}>
      <text>{found === undefined ? "We have no such book." : `Written in ${found.year}`}</text>
    </Screen>
  );
});

const titleOf = (id: string): string =>
  shelf.value.find((one) => `${one.id}` === id)?.title ?? "No such book";

export const all = pages([
  layout(Frame, [
    page(home, Home, { title: "Books" }),
    page(book, One, { title: ({ params }) => titleOf(params.id) }),
  ]),
]);
```

And the app shows the pages:

**`scripts/outside/window/2/src/app.velt`**
```tsx
import { component, LIGHT } from "velvet/native";
import { RouterProvider } from "velvet/native/router";
import { ThemeProvider } from "velvet/kit";
import { all } from "./pages";

export const App = component(() => () => (
  <ThemeProvider theme={LIGHT}>
    <RouterProvider pages={all} />
  </ThemeProvider>
));
```

`Kindred` leads to its page, and the arrow back to the list. The list is the very one that was left, as far down as it was scrolled.

![The list, and one book](images/window-2.png)

## 3. A form

A new book has a title and a year. `useForm` holds what stands in the fields. It is in `velvet/use`, one more package:

**`scripts/outside/window/3/package.velt`**
```ts
  dependencies: {
    "velvet/native": "^0.1.0",
    "velvet/kit": "^0.1.0",
    "velvet/router": "^0.1.0",
    "velvet/native/router": "^0.1.0",
    "velvet/use": "^0.1.0",
  },
```

`velt install`.

The page has a file of its own. `rules` say what is wrong, and with which field. `add` is what happens when nothing is. In the page each field gets its
`model`: it shows what the form has, and writes there. `Field.Root` keeps a field, its label and its error together, for the eye and for a screen reader.
`shown("title")` says what is wrong with the title, but not before somebody has tried to add the book. `watch` waits for the result, and then the new book's
page takes the place of this one.

**`scripts/outside/window/3/src/new-book.velt`**
```tsx
import { component } from "velvet/native";
import { Button, Field, Input, NumberInput } from "velvet/kit";
import { Screen } from "velvet/kit/screens";
import { router } from "velvet/router";
import { useForm } from "velvet/use";
import type { Rules } from "velvet/use";
import { book } from "./routes";
import { shelf } from "./shelf";

type NewBook = { title: string; year: number };

const rules: Rules<NewBook> = (made, issues) => {
  if (made.title.trim() === "") {
    issues.wrong("title", "A book has a title.");
  }
};

async function add(made: NewBook): Promise<number> {
  const id = shelf.value.length + 1;
  shelf.value = [...shelf.value, { id, ...made }];
  return id;
}

export const NewBookPage = component((c) => {
  const r = c.inject(router);
  const adding = useForm(c, { first: { title: "", year: 2027 }, rules, send: add });
  c.watch(
    () => adding.result,
    (id) => {
      if (id !== undefined) {
        r.replace(book.to({ id: `${id}` }));
      }
    },
  );
  return () => {
    const wrong = adding.shown("title");
    return (
      <Screen style={{ padding: 20.0, gap: 14.0 }}>
        <Field.Root invalid={wrong !== null}>
          <Field.Label>Title</Field.Label>
          <Input model={adding.model("title")} />
          {wrong !== null && <Field.Error>{wrong}</Field.Error>}
        </Field.Root>
        <Field.Root>
          <Field.Label>Year</Field.Label>
          <NumberInput model={adding.model("year")} />
        </Field.Root>
        <Button loading={adding.pending} onPress={() => void adding.send()}>Add</Button>
      </Screen>
    );
  };
});
```

It has a place:

**`scripts/outside/window/3/src/routes.velt`**
```tsx
import { route } from "velvet/router";

export const home = route("/");
export const book = route("/books/:id");
export const newBook = route("/new");
```

The list gets a button that leads there. It is written in the page and stands in the bar, as it is one of the page's own. In
`src/pages.velt` change what it imports, `Home`, and the table:

**`scripts/outside/window/3/src/pages.velt`**
```tsx
import { component } from "velvet/native";
import { Link } from "velvet/native/router";
import { Button } from "velvet/kit";
import { Screen, ScreenActions, Screens } from "velvet/kit/screens";
import { layout, page, pages, router } from "velvet/router";
import type { LayoutProps, PageProps } from "velvet/router";
import { NewBookPage } from "./new-book";
import { book, home, newBook } from "./routes";
import { shelf } from "./shelf";
```

**`scripts/outside/window/3/src/pages.velt`**
```tsx
const Home = component(({ inject }) => {
  const r = inject(router);
  return () => (
    <Screen style={{ padding: 8.0 }}>
      <ScreenActions>
        <Button onPress={() => r.push(newBook.to())}>New</Button>
      </ScreenActions>
      {shelf.value.map((one) => (
        <Link key={one.id} to={book.to({ id: `${one.id}` })}>
          <view style={{ padding: 12.0 }}>
            <text>{one.title}</text>
          </view>
        </Link>
      ))}
    </Screen>
  );
});
```

**`scripts/outside/window/3/src/pages.velt`**
```tsx
export const all = pages([
  layout(Frame, [
    page(home, Home, { title: "Books" }),
    page(newBook, NewBookPage, { title: "A new book" }),
    page(book, One, { title: ({ params }) => titleOf(params.id) }),
  ]),
]);
```

`Add` without a title says that a book has one. With one, its page comes, and back leads to the list with the new book in it.

![The form, sent without a title](images/window-3.png)

## 4. Functions on a server

So far each window has books of its own. Now a server has them. The window calls it by functions with their types. Delete `src/shelf.velt`.
Three more packages:

**`scripts/outside/window/4/package.velt`**
```ts
  dependencies: {
    "velvet/native": "^0.1.0",
    "velvet/kit": "^0.1.0",
    "velvet/router": "^0.1.0",
    "velvet/native/router": "^0.1.0",
    "velvet/use": "^0.1.0",
    "velvet/rpc": "^0.1.0",
    "velvet/session": "^0.1.0",
    "velt/net/http/server": "^0.1.0",
  },
```

`velt install`.

One file has a line for each function. Window and server both have it. Between `<` and `>` stands what is sent and what comes back. The rules are here too: the
form asks them, and the server asks them again.

**`scripts/outside/window/4/src/books.velt`**
```tsx
import { serverFn, serverForm } from "velvet/rpc";
import type { Rules } from "velvet/use";

export type NewBook = { title: string; year: number };
export type Book = { id: number; title: string; year: number };

export const books = {
  all: serverFn<void, Book[]>("books/all"),
  one: serverFn<number, Book>("books/one"),
  add: serverForm<NewBook, Book>("books/add"),
};

export const bookRules: Rules<NewBook> = (made, issues) => {
  if (made.title.trim() === "") {
    issues.wrong("title", "A book has a title.");
  }
};
```

The answers are in a file that only the server has. Who may call is said first: here `everyone`. `invalidates` names what is no longer as it was.

**`scripts/outside/window/4/src/answers.velt`**
```tsx
import { handle, handleForm, handlers, ServerFnError } from "velvet/rpc/server";
import { everyone } from "velvet/session";
import { bookRules, books } from "./books";
import type { Book } from "./books";

class Shelf {
  titles: string[] = ["Kindred", "Emma"];
  years: number[] = [1979, 1815];
}

// Requests come on several threads: what they share lies behind a lock.
const shelf = shared(new Mutex<Shelf>(new Shelf()));

/** A book's number is its place on the shelf. */
async function all(): Promise<Book[]> {
  const [titles, years] = shelf.with((s): [string[], number[]] => [[...s.titles], [...s.years]]);
  return titles.map((title, at) => ({ id: at + 1, title, year: years[at] }));
}

export const bookAnswers = handlers(books, {
  all: handle(books.all, { authorize: everyone, handler: () => all() }),
  one: handle(books.one, {
    authorize: everyone,
    handler: async ({ input }) => {
      const found = (await all()).find((one) => one.id === input);
      if (found === undefined) {
        throw new ServerFnError(404, "We have no such book.");
      }
      return found;
    },
  }),
  add: handleForm(books.add, {
    authorize: everyone,
    check: bookRules,
    handler: async ({ input: { title, year } }) => {
      const id = shelf.with((s): number => {
        s.years.push(year);
        return s.titles.push(title);
      });
      return { id, title, year };
    },
    invalidates: () => ["books"],
  }),
});
```

The server is a program of its own:

**`scripts/outside/window/4/src/server.velt`**
```tsx
import { serve } from "velt/net/http/server";
import { createServerApp } from "velvet/rpc/server";
import { bookAnswers } from "./answers";

const KNOWN = "http://127.0.0.1:3000";
const app = createServerApp({ functions: bookAnswers, known: KNOWN });

async function main() {
  await serve({ port: 3000 }, async (request) =>
    (await app.answer(request)) ?? new Response("Nothing is here.", { status: 404 }));
  console.log(`books: ${KNOWN}`);
}
```

The window says once where its server is:

**`scripts/outside/window/4/src/main.velt`**
```tsx
import { run } from "velvet/native";
import { connectTo } from "velvet/rpc/connect";
import { App } from "./app";

async function main() {
  connectTo({ url: process.env["BOOKS"] ?? "http://127.0.0.1:3000" });
  await run({ title: "Books", width: 420.0, height: 640.0 }, () => <App />);
}
```

`useData` asks for something, under a name. Until the answer is there it is `pending`. When a function says that `"books"` has changed, whoever shows it asks
again by itself. This is all of
`src/pages.velt`:

**`scripts/outside/window/4/src/pages.velt`**
```tsx
import { component, useData } from "velvet/native";
import { Link } from "velvet/native/router";
import { Button } from "velvet/kit";
import { Screen, ScreenActions, Screens } from "velvet/kit/screens";
import { layout, page, pages, router } from "velvet/router";
import type { LayoutProps, PageProps } from "velvet/router";
import { books } from "./books";
import { NewBookPage } from "./new-book";
import { book, home, newBook } from "./routes";
import { Wrong } from "./wrong";

/** What stands around every page: a bar with its title, and the way back. */
const Frame = component<LayoutProps>(({ slots }) => () => <Screens>{slots.default?.()}</Screens>);

const Home = component(({ inject }) => {
  const r = inject(router);
  const all = useData("books", () => books.all());
  return () => (
    <Screen style={{ padding: 8.0 }}>
      <ScreenActions>
        <Button onPress={() => r.push(newBook.to())}>New</Button>
      </ScreenActions>
      {all.match({
        pending: () => <text>Looking</text>,
        error: (e) => <Wrong error={e} again={() => void all.refresh()} />,
        ready: (found) => (
          <>
            {found.map((one) => (
              <Link key={one.id} to={book.to({ id: `${one.id}` })}>
                <view style={{ padding: 12.0 }}>
                  <text>{one.title}</text>
                </view>
              </Link>
            ))}
          </>
        ),
      })}
    </Screen>
  );
});

const One = component<PageProps<typeof book>>(({ props, inject, effect }) => {
  const r = inject(router);
  const id = Number(props.params.id);
  const found = useData(() => ["book", id], () => books.one(id));
  effect(() => {
    r.title = found.value?.title ?? "A book";
  });
  return () => (
    <Screen style={{ padding: 20.0 }}>
      {found.match({
        pending: () => <text>Looking</text>,
        error: (e) => <Wrong error={e} again={() => void found.refresh()} />,
        ready: (one) => <text>{`Written in ${one.year}`}</text>,
      })}
    </Screen>
  );
});

export const all = pages([
  layout(Frame, [
    page(home, Home, { title: "Books" }),
    page(newBook, NewBookPage, { title: "A new book" }),
    page(book, One, { title: "A book" }),
  ]),
]);
```

A server may not be there. Then a person should read that, and be able to try again:

**`scripts/outside/window/4/src/wrong.velt`**
```tsx
import { component } from "velvet/native";
import { Button } from "velvet/kit";
import { Unreachable } from "velvet/rpc";

/** What went wrong, for whoever sits there, and a way to try once more. */
export const Wrong = component<{ error: Error; again: () => void }>(({ props }) => () => (
  <view style={{ gap: 12.0, align: "start", padding: 12.0 }}>
    <text>
      {props.error instanceof Unreachable ? "There is no way to the server." : props.error.message}
    </text>
    <Button onPress={() => props.again()}>Try again</Button>
  </view>
));
```

The form sends to the server's function now. What it imports is another thing, and what it gives is the whole book. Below `Add` stands `adding.error`, for
when the server can't be reached. All of it:

**`scripts/outside/window/4/src/new-book.velt`**
```tsx
import { component } from "velvet/native";
import { Button, Field, Input, NumberInput } from "velvet/kit";
import { Screen } from "velvet/kit/screens";
import { router } from "velvet/router";
import { useForm } from "velvet/rpc";
import { bookRules, books } from "./books";
import { book } from "./routes";

export const NewBookPage = component((c) => {
  const r = c.inject(router);
  const adding = useForm(c, books.add, { first: { title: "", year: 2027 }, rules: bookRules });
  c.watch(
    () => adding.result,
    (made) => {
      if (made !== undefined) {
        r.replace(book.to({ id: `${made.id}` }));
      }
    },
  );
  return () => {
    const wrong = adding.shown("title");
    return (
      <Screen style={{ padding: 20.0, gap: 14.0 }}>
        <Field.Root invalid={wrong !== null}>
          <Field.Label>Title</Field.Label>
          <Input model={adding.model("title")} />
          {wrong !== null && <Field.Error>{wrong}</Field.Error>}
        </Field.Root>
        <Field.Root>
          <Field.Label>Year</Field.Label>
          <NumberInput model={adding.model("year")} />
        </Field.Root>
        <Button loading={adding.pending} onPress={() => void adding.send()}>Add</Button>
        <text>{adding.error?.message ?? ""}</text>
      </Screen>
    );
  };
});
```

`velt run src/server.velt` in one terminal, `velt run` in another. A book that is added is in every window that is opened after it. Who has signed in, and
what is kept when the server ends, is in [A whole app](full-stack.md): its server is the same for a window.

![Without a server](images/window-4.png)

## 5. A test

A test needs no screen and no network. It makes the window, and does what a person would: it presses what is called `New`, and writes into what is called
`Title`. What it reads is what a screen reader is told. So a button without a name isn't found by the test either.

`TestAsker` runs the server's functions right here, with everything that a call goes through.

**`scripts/outside/window/5/tests/books.test.velt`**
```tsx
import { expect, it } from "velt/test";
import { Stage } from "velvet/native";
import { TestAsker } from "velvet/rpc/testing";
import { bookAnswers } from "../src/answers";
import { App } from "../src/app";

/** The next pictures, until `words` are heard. */
async function hears(stage: Stage, words: string): Promise<void> {
  const end = performance.now() + 5000.0;
  while (!stage.heard().includes(words) && performance.now() < end) {
    await sleep(1);
    stage.update();
    stage.frame();
  }
  expect(stage.heard()).toContain(words);
}

it("adds a book, and shows it", async () => {
  await new TestAsker(bookAnswers).run(async () => {
    const stage = new Stage(420.0, 640.0, 1.0, () => <App />);
    await hears(stage, 'link "Kindred"');
    stage.act("button", "New", "press");
    await hears(stage, 'heading "A new book"');
    stage.act("button", "Add", "press");
    await hears(stage, "A book has a title.");
    stage.act("textbox", "Title", "setText", { text: "Persuasion" });
    stage.act("button", "Add", "press");
    await hears(stage, 'heading "Persuasion"');
    stage.act("button", "Back", "press");
    await hears(stage, 'heading "Books"');
    await hears(stage, 'link "Persuasion"');
    stage.dispose();
  });
});
```

`velt test` runs it. An answer takes a moment, also here: so `hears` waits for the words, and not for a time.

## 6. Tabs, and a list beside its book

A wide window has room for the list and a book next to each other. A narrow one hasn't. The app says what belongs together, and the kit puts it where there
is room.

A second place first, and a page for it:

**`scripts/outside/window/6/src/routes.velt`**
```tsx
import { route } from "velvet/router";

export const home = route("/");
export const book = route("/books/:id");
export const newBook = route("/new");
export const about = route("/about");
```

**`scripts/outside/window/6/src/about.velt`**
```tsx
import { component } from "velvet/native";
import { Screen } from "velvet/kit/screens";

export const AboutPage = component(
  () => () => (
    <Screen style={{ padding: 20.0 }}>
      <text>Books that somebody here has read.</text>
    </Screen>
  ),
);
```

In `src/pages.velt` the table says two new things. `tab` is a part of the app that one comes to by a press on its name. `list` is a page with the pages that
are opened from it:

**`scripts/outside/window/6/src/pages.velt`**
```tsx
export const all = pages([
  layout(Frame, [
    tab({ title: "Books" }, [
      list(home, Home, { title: "Books" }, [
        page(newBook, NewBookPage, { title: "A new book" }),
        page(book, One, { title: "A book" }),
      ]),
    ]),
    tab({ title: "About" }, [page(about, AboutPage, { title: "About" })]),
  ]),
]);
```

The table takes these from packages that are there already, so nothing is to install:

**`scripts/outside/window/6/src/pages.velt`**
```tsx
import { CLEAR, component, fade, useData } from "velvet/native";
import type { Color } from "velvet/native";
import { Link } from "velvet/native/router";
import { Button, useTheme } from "velvet/kit";
import { Screen, ScreenActions, Screens } from "velvet/kit/screens";
import { layout, page, pages, router } from "velvet/router";
import type { LayoutProps, PageProps } from "velvet/router";
import { besideOf, list, tab } from "velvet/router/tabs";
import { AboutPage } from "./about";
import { books } from "./books";
import { NewBookPage } from "./new-book";
import { about, book, home, newBook } from "./routes";
import { Wrong } from "./wrong";
```

`Frame` is as it was: `Screens` shows the tabs, now that there are some.

**`scripts/outside/window/6/src/pages.velt`**
```tsx
/** What stands around every page: a bar with its title, the way back, and the tabs. */
const Frame = component<LayoutProps>(({ slots }) => () => <Screens>{slots.default?.()}</Screens>);
```

Beside an open book the list should show which one that is. `besideOf` knows it. In a narrow window, where the book lies over the list, it says `null`. `useTheme`
gives the colours that hold now. This is `Home`:

**`scripts/outside/window/6/src/pages.velt`**
```tsx
const Home = component(({ inject }) => {
  const r = inject(router);
  const all = useData("books", () => books.all());
  const theme = useTheme();
  /** What stands behind a book in the list: a little colour when it is the one beside it. */
  const behind = (id: number): Color => {
    const isOpen = besideOf(r)?.chosen?.href === book.to({ id: `${id}` }).href;
    return isOpen ? fade(theme().primary, 0.14) : CLEAR;
  };
  return () => (
    <Screen style={{ padding: 8.0 }}>
      <ScreenActions>
        <Button onPress={() => r.push(newBook.to())}>New</Button>
      </ScreenActions>
      {all.match({
        pending: () => <text>Looking</text>,
        error: (e) => <Wrong error={e} again={() => void all.refresh()} />,
        ready: (found) => (
          <>
            {found.map((one) => (
              <Link key={one.id} to={book.to({ id: `${one.id}` })}>
                <view style={{ padding: 12.0, background: behind(one.id) }}>
                  <text>{one.title}</text>
                </view>
              </Link>
            ))}
          </>
        ),
      })}
    </Screen>
  );
});
```

And the window begins wider:

**`scripts/outside/window/6/src/main.velt`**
```tsx
import { run } from "velvet/native";
import { connectTo } from "velvet/rpc/connect";
import { App } from "./app";

async function main() {
  connectTo({ url: process.env["BOOKS"] ?? "http://127.0.0.1:3000" });
  await run({ title: "Books", width: 900.0, height: 640.0 }, () => <App />);
}
```

Pull the window narrow while a book is open. The tabs go to the bottom and the book lies over the list, with a way back. Pull it wide, and both are
there again. Nothing is made anew: what was written in a field still stands there.

![Wide, and narrow](images/window-5.png)

A test for a wide window. It goes at the end of `tests/books.test.velt`:

**`scripts/outside/window/6/tests/books.test.velt`**
```tsx
it("has the list beside a book where there is room, and a tab for the rest", async () => {
  await new TestAsker(bookAnswers).run(async () => {
    const stage = new Stage(900.0, 640.0, 1.0, () => <App />);
    await hears(stage, 'link "Kindred"');
    stage.act("link", "Kindred", "press");
    await hears(stage, "Written in 1979");
    // (The list is still there.)
    await hears(stage, 'link "Emma"');
    stage.act("link", "About", "press");
    await hears(stage, "Books that somebody here has read.");
    stage.act("link", "Books", "press");
    await hears(stage, "Written in 1979");
    stage.dispose();
  });
});
```

## 7. A look of your own

Nothing of the kit's look is fixed. There are three ways to another one, and each is small: other colours, other forms for all parts of a kind, and a part of
your own in place of the kit's. Here are the first and the last.

`DAY` and `NIGHT` are the kit's two themes with a few things changed. `GlassTabs` draws the tabs, as glass that floats over the page. It is given the tabs, and
`go` leads to one. `MINE` says where it is used: in a narrow window.

**`scripts/outside/window/7/src/look.velt`**
```tsx
import { component, DARK, fade, LIGHT, rgb, signal } from "velvet/native";
import type { Theme } from "velvet/native";
import { ADAPT, useTheme } from "velvet/kit";
import type { Adapt } from "velvet/kit";
import type { ScreenTabs } from "velvet/kit/screens";

/** Whether somebody wants it dark. */
export const dark = signal(false);

const GREEN = rgb(0x1f7a5c);
export const DAY: Theme = {
  ...LIGHT,
  primary: GREEN,
  primaryText: rgb(0x14614a),
  focus: GREEN,
  radius: 14.0,
};
export const NIGHT: Theme = {
  ...DARK,
  primary: GREEN,
  primaryText: rgb(0x7fd8b6),
  focus: rgb(0x7fd8b6),
  radius: 14.0,
};

/** The tabs as glass that floats over the page. */
const GlassTabs = component<{ of: ScreenTabs }>(({ props }) => {
  const theme = useTheme();
  return () => {
    const t = theme();
    return (
      <view
        role="navigation"
        label="Places"
        style={{
          direction: "row",
          alignSelf: "center",
          margin: 12.0,
          padding: 4.0,
          radius: 28.0,
          background: fade(t.background, 0.75),
          backdropBlur: 14.0,
          borderWidth: 1.0,
          borderColor: t.line,
          pointerEvents: "auto",
        }}
      >
        {props.of.tabs.map((one) => (
          <view
            key={one.title}
            role="link"
            label={one.title}
            selected={one.open}
            focusable
            onPress={() => one.go()}
            style={{
              padding: 12.0,
              radius: 24.0,
              background: one.open ? fade(t.primary, 0.14) : undefined,
            }}
          >
            <text style={{ color: one.open ? t.primaryText : t.text }}>{one.title}</text>
          </view>
        ))}
      </view>
    );
  };
});

/** In a narrow window the tabs are ours. Everywhere else they are the kit's. */
export const MINE: Adapt = {
  ...ADAPT,
  narrow: { screens: { float: true, tabs: (tabs) => <GlassTabs of={tabs} /> } },
};
```

The app gives both to the `ThemeProvider`. No page and no button is told of it:

**`scripts/outside/window/7/src/app.velt`**
```tsx
import { component } from "velvet/native";
import { RouterProvider } from "velvet/native/router";
import { ThemeProvider } from "velvet/kit";
import { dark, DAY, MINE, NIGHT } from "./look";
import { all } from "./pages";

export const App = component(() => () => (
  <ThemeProvider theme={dark.value ? NIGHT : DAY} adapt={MINE}>
    <RouterProvider pages={all} />
  </ThemeProvider>
));
```

Whether it is dark is a signal, so a switch can have it as its `model`:

**`scripts/outside/window/7/src/about.velt`**
```tsx
import { component } from "velvet/native";
import { Switch } from "velvet/kit";
import { Screen } from "velvet/kit/screens";
import { dark } from "./look";

export const AboutPage = component(() => () => (
  <Screen style={{ padding: 20.0, gap: 14.0 }}>
    <text>Books that somebody here has read.</text>
    <Switch model={dark}>Dark</Switch>
  </Screen>
));
```

![Ours, by day and by night](images/window-6.png)

Who uses glass has to see to it that words on it can be read over anything. The background here is three quarters full for that reason.

`adapt` knows more than `narrow`: `ios`, `android`, `mac`, `windows`, `linux`, and `touch` for a finger. So the same app can have glass on a phone of one kind
and the kit's tabs on another. All that can be changed is in [Screens](epics/E42-screens.md#3-a-design-of-your-own).

The test opens a narrow window, goes to the other tab and makes it dark. It finds the glass by its name, and asks which colour it has. These are imported now:

**`scripts/outside/window/7/tests/books.test.velt`**
```tsx
import { expect, it } from "velt/test";
import { AppWindow, CLEAR, elements, fade, Stage } from "velvet/native";
import type { Color } from "velvet/native";
import { TestAsker } from "velvet/rpc/testing";
import { bookAnswers } from "../src/answers";
import { App } from "../src/app";
import { dark, DAY, NIGHT } from "../src/look";
```

And at the end:

**`scripts/outside/window/7/tests/books.test.velt`**
```tsx
/** The colour behind what a reader calls `label`. */
function behind(label: string): Color {
  return elements.style[elements.label.indexOf(label)].background ?? CLEAR;
}

it("has its tabs in a narrow window too, and is dark for who wants it", async () => {
  await new TestAsker(bookAnswers).run(async () => {
    // (What is another in a narrow window asks the window, so the test says how wide that is.)
    const narrow = new AppWindow(null, {
      place: { width: 320.0, height: 640.0, maximized: false, at: null },
    });
    const stage = new Stage(320.0, 640.0, 1.0, () => <App />, narrow);
    // (Ours have another name than the kit's.)
    await hears(stage, 'navigation "Places"');
    expect(behind("Places")).toBe(fade(DAY.background, 0.75));
    stage.act("link", "About", "press");
    await hears(stage, 'link "About" selected');
    stage.act("switch", "Dark", "press");
    await hears(stage, 'switch "Dark" checked');
    expect(dark.value).toBe(true);
    expect(behind("Places")).toBe(fade(NIGHT.background, 0.75));
    stage.dispose();
  });
});
```

## 8. To hand on

What the system knows about the app is in a file of its own, beside `package.velt`. The `id` is yours for ever: a domain of yours, turned round. `icon.png` is a
square picture, 1,024 points wide. `velvet/app` stands under `devDependencies`, as only the packing needs it:

**`scripts/outside/window/8/package.velt`**
```ts
    "velt/net/http/server": "^0.1.0",
  },
  devDependencies: { "velvet/app": "^0.1.0" },
```

`velt install`, and the file itself:

**`scripts/outside/window/8/app.config.velt`**
```tsx
import type { AppConfig } from "velvet/app";

export const app: AppConfig = {
  title: "Books",
  id: "com.example.Books",
  icon: "icon.png",
  category: "utility",
};
```

`velt pack linux` makes one archive. Whoever has it unpacks it and starts the program in it. It has the app's licences along, and those of all it uses.

What is tried of that, and what isn't:

| | |
|---|---|
| Linux, x86-64 | **The trial of this page does it:** the app of step 8, which knows nothing of this repository, is packed, unpacked in another folder, and shows its window there. (Where the trial finds no `xvfb-run`, it says that it didn't start it.) |
| Windows, `velt pack windows`; a Mac, `velt pack mac` | Velvet's own apps are packed there, and start. No app from outside this repository has been yet, and nothing is signed. |
| `velt pack` itself | The command comes with a coming Velt. Until then the packer in `velvet/app` is built and run from its file, as `scripts/outside/pack-window.sh` does it. It asks for a Velt that links for older systems, as a release does; `scripts/outside/link-kit.sh` makes one from source. |

The server goes its own way: [`velt pack web`](start.md#to-another-machine) packs one. In `src/main.velt` the window then needs its address: `BOOKS`, or
what you write there.

## Where it goes on

[A whole app](full-stack.md): what is kept, signing in, and things that only their owner may take away. [Writing a package](extending.md). And
[`apps/shelf-window`](../apps/shelf-window), a window over a server with both.
