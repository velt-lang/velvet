# E38: pages by their address

`velvet/router`: one table of an app's pages, layouts that stay standing, links that can't be wrong, back and forward; the same for a page in a
browser, a server's answer, a window and a phone. The types are files, [packages/router](../../packages/router/src), with bodies that say `stub`;
[common/types](../../common/types) holds what must compile, what must not, and the same for `tsc`.

## What one writes

```tsx
// routes.ts: no tag in it, so all targets share it.
export const books = route("/books", { query: { q: text(), page: number(1) } });
export const book = route("/shelves/:shelf/books/:id");

// pages.tsx: which component shows which. One table for each target.
const Book = component<PageProps<typeof book>>(({ props, useData, inject }) => {
  const r = inject(router);
  const found = useData(() => ["book", props.params.id], () => api.book(props.params.id));
  return () => found.match({ ready: (b) => b === null ? r.missing() : <h1>{b.title}</h1> });
});
export const all = pages([
  layout(Shell, [
    page(books, Books, { title: "Books" }),
    layout(shelf, ShelfFrame, [page(book, Book)]),
    moved(oldBook, ({ params }) => book.to({ shelf: "all", id: params.number })),
  ]),
], { missing: NotFound });

<RouterProvider pages={all} />                              // the whole app
<Link to={book.to({ shelf: "a", id: b.id })}>Kindred</Link>  // without `id`: a compile error
```

In a window the routes are the same file, and the table is the window's own:

```tsx
// window.tsx
import { component } from "velvet/native";
import { NativeOut } from "velvet/native/out";
import { Link, RouterProvider } from "velvet/native/router";
import { layout, page, pages } from "velvet/router";
import type { LayoutProps } from "velvet/router";
import { book, books } from "./routes";

const Shell = component<LayoutProps>(({ slots }) => () => (
  <view>
    <Link to={books.to()}><text>Books</text></Link>
    <Link to={book.to({ shelf: "a", id: "7" })} label="Kindred" />
    {slots.default?.()}
  </view>
));
const all = pages<NativeOut>([layout(Shell, [page(books, Books), page(book, Book)])]);

// It begins at `start`, or at "/" without one. Of the addresses that reach the app from outside only these are its own.
export const App = component(() => () => (
  <RouterProvider pages={all} start={books.to()} links={["shelf:", "https://shelf.example"]} />
));
```

## Decided

1. **A route is a value, a link takes a `Place`, and only a route makes one.** So a link to nowhere doesn't compile, and no global type has to be
   registered. The params are read from the path's text by the type checker. A query's values have a type and a usual value; what can't be read is
   the usual one, never an error. Params are texts: what they mean, the page knows.
2. **Routes are shared, tables are not.** `Pages<O>` belongs to a target's `Out`. A component of the core fits in every table, `<div>` pages only in a page's:
   anything else is a compile error. A table of core components alone, `Pages<Out>`, is for all targets.
   A page and a server share one table, `Pages<Html>`, in one file that imports `velvet/web` and `velvet/web/router` alone.
3. **A level stands as long as its own params are the same.** Another page in a layout: the layout stays, with its state and its elements. Another
   book on the same route: the page is another one, with new state. Only the query is another: the page stays, its props change. (Vue, SvelteKit and SignalX
   keep the page and its state from book to book; Vue's and SvelteKit's guides say what to look out for then.)
4. **Data belongs to the component that asks**, with `useData`; there is no second way to load. The setups of all new levels run in one go, so their loads
   start together. A layout that shows its slot only when its own data is there makes those inside wait: that is its choice.
5. **Titles, guards, faults** stand in the table: `title`, `beforeEnter`, `failed`. The nearest `failed` is taken: the page's, a layout's, the table's; the layouts
   around stay. A guard is no lock: who may see something, the server's function says.
6. **The router is the request's, the page's or the window's**: `inject(router)`. `RouterProvider` makes it. The table has no state and may stand at the
   top of a module.

## What happens when

| | browser | server | window, phone |
|---|---|---|---|
| the address | the browser's; `base` in front | the request's | none is seen; a stack |
| `Link` | `<a href>`; a plain click stays here, one with a modifier key or another button is the browser's | `<a href>` | something to press, a link for readers |
| the guards | at each change; not for the first page when it takes over a server's: they ran there | before anything is written | at each change, and for the first page |
| while the next page loads | the old one stays until all is there that isn't `late`; `pending` is true | it is waited for | as in a browser |
| `/books/`, `/books//7` | sent on to `/books`, `/books/7`: one page has one address; capitals count. `//books` is missing, as it reads as another host. What a route doesn't know of the query stays in the address while one is there | 308 | as in a browser |
| `/books/%zz`, `%00` | the table's `missing` | 404 | as in a browser |
| no such page, `missing()` | the table's `missing` | the same, 404 | the same |
| `redirect()`, a guard's place | `replace` | 303; `moved` 308 | `replace` |
| back | the page is made anew and scrolled to where it was, once its data is there | | it was kept: its state, its scrolling and its focus, and its effects ran meanwhile. Its guards are asked again, and one that says no ends it unseen. What one comes back from ends. `keep` (10) pages stay under the one that is seen; the lowest beyond that ends, and is made anew when one gets there |
| at the first page | the browser leaves | | a phone's system has it, and leaves the app |
| an address from outside | the browser's | the request's | followed when it begins with one of the provider's `links`, a scheme (`shop:`) or an origin (`https://shop.example`), exactly, capitals too; any other is dropped without a word, and so is one of more than 2,000 characters. An entry of `links` that is neither throws when the provider is made. **The one that opens the app** is its first page, and under it lie the pages one would have come by, so that back leads somewhere: the page the app begins at, then each beginning of its path that a page has (`/books` under `/books/7`); none of them is made before one goes back to it. **One that comes while the app runs** is gone to from where one is. Where no page has it, the table's `missing`. Guards are asked as for any page. An address only shows a page: nothing is done because one came |

A change: `beforeLeave`, `beforeEach`, `beforeEnter`; the setups and loads of the new levels; the address and the page at once; `afterEach`, title, focus, scrolling. So the setup of what comes runs before the end of what goes, in each target; one that is given up before it was shown ends with its cleanups and `onUnmounted`, without an `onMounted`. A second change
while the first is under way takes its place. To where one is: nothing. A change that comes to nothing (a guard throws, or another one overtakes it) leaves no trace in the history: a browser that went back already is sent forward again. Guards that send on and on: after ten an error with the last two places.

**Nothing leads out of the app.** A `Place` comes only from a route, by `to` or by `resolve`, which gives null for another origin or scheme, `//host`, `/\host` and control characters. So
"back to where one was before signing in" may read its address from the query.

**After a change, in a browser:** the title is set and read out, the focus goes to the beginning of the outermost level that is new or to what has `autofocus`, the page is
scrolled to its top or to the `#id`. When only the query changed: none of these. A menu's current link has `aria-current="page"`.

**Not saved yet:** `r.beforeLeave(() => form.changed, () => ask("Leave without saving?"))` in the setup; it ends with the component. Two functions, because a tab that closes can only be asked at once;
an own question is for a change within the app. Nobody is asked for another query or `#id` of the same page: nobody leaves it. A browser's back can't be stopped, so it is undone and asked about.

**Errors in a page's script that is released** have a number for their text, after the path that it is about; while one develops, and on a server and in a window, the whole text is there.

| | |
|---|---|
| 1 | The path doesn't begin with one "/", or has a "?", "#", "%" or something else in it that no path has. |
| 2 | It has an empty part, or a "/" at its end. |
| 3 | Something stands after `:name*`, which takes all the rest. |
| 4 | It has a pattern that isn't known, or a param whose name can't be: `:name` is a whole part, `:name*` all the rest. |
| 5 | Two params have the same name. |
| 6 | `to`: a param is empty. |
| 7 | `to`: what is given for `:name*` has a "/" at its begin or end, or two side by side. |
| 8 | `to`: no address can have these params: ".." for one, or a control character. |
| 9 | `pages`: the path has the same addresses as one before it. |
| 10 | `pages`: the path stands in a layout's list and doesn't begin as the layout's does. |
| 11 | Guards send on without an end; the address is the last one. |

## How others do it

| | Taken | Otherwise here |
|---|---|---|
| [SignalX](https://github.com/signalxjs/router) | the names: `Link` with `to`, `RouterView`, `push` `replace` `back` `forward` `resolve`, `beforeEach` `afterEach` `beforeEnter`; a history that a target gives (web, memory); fixed parts before params; the link's rules for a click | its params are any text by any name. A layout there has a `RouterView` in it, here a slot, which is typed and can be tried without a router. Its hooks (`useRoute`, `useParams`) are props and `inject(router)` here |
| [Vue Router](https://router.vuejs.org/guide/advanced/typed-routes.html) | `:name`, `:rest*` | types for its routes come from a map that a plugin writes; [the page is kept](https://router.vuejs.org/guide/essentials/dynamic-matching.html) when a param changes |
| [TanStack Router](https://tanstack.com/router/latest/docs/framework/react/guide/type-safety) | params and [query](https://tanstack.com/router/latest/docs/framework/react/guide/search-params) typed to the link, usual values for what can't be read, [a question before leaving](https://tanstack.com/router/latest/docs/framework/react/guide/navigation-blocking) | it finds a link's type among all routes, registered for the whole program; its guide says how to keep that quick. A value needs no search |
| [React Router](https://reactrouter.com/start/framework/data-loading) | loads of all levels at once; no level guards another one's data | `loader`s beside the components, types from generated files; ours is `useData` alone |
| [Solid Router](https://github.com/solidjs/solid-router) | plain `<a>`, `aria-current` and no classes of its own; a question before leaving that can be answered later | loading ahead at a pointer: later |
| [SvelteKit](https://svelte.dev/docs/kit/accessibility) | the title read out, the focus set back, `autofocus`; [all loads at once](https://svelte.dev/docs/kit/load) | routes from folders; [the page is kept](https://svelte.dev/docs/kit/state-management) when a param changes |
| [.NET MAUI Shell](https://learn.microsoft.com/en-us/dotnet/maui/fundamentals/shell/navigation) | addresses in an app without an address bar; a stack; leaving can be put off until somebody has answered | addresses are texts, a wrong one throws when it runs |
| [React Navigation](https://reactnavigation.org/docs/deep-linking/), [Android's app links](https://developer.android.com/training/app-links) | the app names the beginnings of the addresses that are its own, a scheme of its own and its site's origin; what stands behind is the path; the system is told of them apart, in the app's settings | no `*` in a host: each origin is written out. A scheme's address has no host: `shop://books/7` is `/books/7` |
| [Flutter's Navigator](https://api.flutter.dev/flutter/widgets/Navigator/defaultGenerateInitialRoutes.html), [React Navigation's `initialRouteName`](https://reactnavigation.org/docs/configuring-links/), [Android's synthetic back stack](https://developer.android.com/guide/navigation/backstack) | an app that a link opens gets the pages under it that one would have come by: Flutter pushes each beginning of the path, React Navigation the navigator's first screen, Android the start of each graph on the way | the beginnings of the path that the table has, and the start under them; no word for it in an app. They are entries of the history only: a page is made when one gets there |
| [React Navigation's stack](https://reactnavigation.org/docs/navigation-lifecycle/), [SwiftUI's NavigationStack](https://developer.apple.com/documentation/swiftui/navigationstack), [Android's Navigation](https://developer.android.com/guide/navigation/backstack) | a screen that another is pushed onto stays as it is and is shown again by back; what is popped ends; each screen has a container of its own | React Navigation keeps every screen of a stack and tells it of focus and blur; here a number of them, `keep`. Android's fragments lose their views under another and get saved state back; here the elements themselves stay. No event for "seen again" yet |

The browser's [Navigation API](https://developer.mozilla.org/en-US/docs/Web/API/Navigation_API) does the focus and the scrolling itself, but is new in 2026: the history API first.

## Later, and what keeps the way open

- **A page's code when it is visited:** a second kind of `show` for `page`; the title and the guard stand in the table, so they are known before.
- **Loading ahead when a link is pointed at:** loads have keys, and lie in `Last`; a page would name its loads in its options.
- **Movement between pages:** `Move` says from where, to where and which way.
- **Several stacks** (a phone's tabs): a second `RouterProvider`. Not tried.
- Optional parts of a path: two routes.

## Steps

1. Matching, `to`, `resolve`, `MemoryHistory`, with tests that need no target: among them every way out of the app that is known, given to `resolve`, `to` and `moved`, and what can't be decoded. 2. `Router` and `RouterView` over the core; `common/apps/pages` takes them in place of
its own. 3. The page: click, history, focus, scrolling, taking over a server's page, and making the next page while the old one is still seen. 4. The server: status, title, redirect; two requests at once, each with a slow guard, that never see the other's stores. 5. The window's stack; a phone's back.

## Open

- **The checker:** four params at most, as a type can't refer to itself yet: a path with more is a type error that says so. `oneOf<"title" | "year">("title", "year")` says its type.
