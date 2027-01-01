# L15: velvet/router

**Goal.** An app's pages by their address, for every target from one file of routes: layouts that stay standing, links that can't be wrong, back and forward.
Whoever comes to a page by a link, by its address or by back sees the same.

**Folder:** `packages/router`, its page's half in `packages/router/browser` (TypeScript), and `packages/web-router`: what has tags, `Link` and `RouterProvider` for a page and a server (`src/lib.velt`), where the addresses are
kept (`src/history`, the one thing that differs), and a provider for a page or a server alone (`src/page.velt`, `src/ssr.velt`). It is a package of its own so that a page without a router takes none of it in: `velvet/web` and `velvet/web/ssr` don't name it. Its half in a page's
script is `packages/web/browser/routing.ts`. **Uses** `velvet/core` alone. **Check:** `scripts/quick.sh router`,
and `common/types/check.sh` for the types.

## What is there

What an app asks for: `route.ts` (a path's params as types, query fields, `Place`), `pages.velt` (the table), `router.ts` (`Router`; how a change goes stands
above it), `history.ts`, `view.velt` (`RouterView`), `create.velt`. `Link` and `RouterProvider` are there for a page (`packages/web/browser`: `routing.ts`, `link.ts`, `address.ts`, `arrival.ts`) and for a server (`packages/web-router`), and for a window (`packages/native-router`, `velvet/native/router`: its addresses are kept in memory, a phone's "back" and addresses from outside come in by the window's `onBack` and `onLink`; a page that one comes back to is made anew there until step 7). [E38](../epics/E38-router.md): what is decided and why, what happens when on each target, how others do it.
Which import for what: `velvet/router` for routes, tables and `inject(router)`; `velvet/web/router` for a file that a page and a server share, the usual one, with a table `Pages<Html>`; `velvet/web/router/page` and
`velvet/web/router/ssr` give a `RouterProvider` for a table with components that want the page's `root` or the server's `request`. `common/types`: `right/router.velt`, `both/routes.ts` with `both/router.tsx`, and 16 programs `wrong/router_*.velt` that must not compile. Pieces 1 to 3 are done. 1 and 2: `path.ts` (a route's path taken apart, an address read), `field.ts` (the query), `route.ts`, `entry.ts` and `table.ts` (which line has an address), `resolve.ts` (its `Place`), `history.ts`. 3: `spot.ts` (what an address comes to, level by level), `moves.ts` (how one gets to the next: who is asked, what is begun, when it is shown), `steps.ts` (where the history is beside the page that is shown), `seat.ts` (a place for a level, and the level in it).
**A `.ts` file in `src` is one source for both halves:** Velt compiles it, and `tsc` and the page's bundler read the same file. So it says `number` and `boolean`, has no `i64`, no `Out`, and nothing of Velt's own. `browser/tests.mjs` runs the package's tests on the page's half.
Written twice are `pages.velt` (`browser/pages.ts`), as a page's types have no `Out`, and the components, `view.velt` (`browser/view.ts`), as a page's render gives what Velt's writes. Keep these two small: what can be decided without a target belongs in `moves.ts`.
**Tests:** `tests/moves.test.velt` with a screen of a few lines, and `tests/chance.test.velt`, changes by chance in the middle of each other, both on both halves; `tests/view.test.velt` in a target that shows once; `packages/web/browser/tests/router.page.tsx` in a browser, with `packages/web/browser/routing.ts`, which makes a page's router; `tests/blocks.velt`, that requests leave nothing.

## What to do

1. (Done.) **Paths, without any target:** a path taken apart, `Place.of`, the query's fields, which entry has an address, `resolve`, `MemoryHistory`. Tests first, among them: a fixed part before a param before
   `:rest*`, whatever the order; two entries for the same addresses and a page outside its layout's route throw and name both; what `to` writes `resolve` reads, for any text in a param; what can't be
   decoded is nobody's.
2. (Done.) **Nothing leads out of the app.** `ownPath(address)` of `velvet/core` is the one check, with its own tests: use it in `resolve`, and write no second one. Take the text that it gives, not the one it was given. A whole
   address (`https://…`, a `Referer`) is compared with the app's own origin first, then what stands behind it goes to `ownPath`. It refuses `.` and `..` as parts, so a relative link is worked out before. It lets `/a//b` through:
   the router's one form for an address decides about that. After `?` and `#` anything may stand, so an address in the query is asked for again. Yours to test is the way through the router: what `resolve`, a param in `to`, and `moved` give
   passes `ownPath`, whatever text went in.
3. (Done.) **`Router` and `RouterView`**: levels that stay and levels that are new, guards in their turn, a second change during the first, ten guards in a row, `beforeLeave` that ends with its component.
4. (Done.) **The page:** the click, `popstate`, `base`, title, focus, scrolling, a tab that closes. Takeover: the first page's guards don't run again.
5. (Done.) **The server:** the status, 303, 308, 404, the title; `beforeEnter` before anything is written. Two requests at once, each with a slow guard: neither sees the other's stores.
6. (Done for a page and a server.) **`common/apps/visits`** has this router: a guard, a page that is missing, a question before leaving, a load that fails and is tried again, another param of the same page.
   `pages` keeps the small router of its own until a window has a `RouterProvider`: till then it is what a window is looked at with.
7. (Done, but for what is named below.) **A window's stack:** `src/stack.velt`, and `packages/native-router/src/levels.velt` for how a window shows it.

**Common apps:** `pages`; `late` and `faults` have to stay green inside of one.

**Budget:** an app that doesn't import it pays nothing, a page's script nor a server's program. For one that does there is no number yet: measure steps 3 and 4 and write a line for the script's size into `common/budgets.txt`. As a first
mark: 3 KB with gzip, matching in one pass over the path's parts, and no pattern that is made anew for each request.

## How the levels go

A level is a small component of the router's own, without tags. `RouterView` shows the outermost one, and each layout's slot has the next one in it.

- **Its setup asks for `out.begins()`.** So what is begun there sees all that the layouts around it provide. One for the whole router, at the top, would not do.
- **A change** finds the outermost level that is another one, and that level begins what is new, once. What is further in is made plainly inside of it, and `ready` waits for the loads of all of it. When it is ready
  the address, `Router.place` and what the level gives in its render change in one turn: the old one ends, the new one is in its place and mounted.
- **Another change in the middle:** `end()` on what is under way, wherever it is, and the next is begun at its own level, which may be further out. What isn't shown yet also ends with the level that began it.
- **A layout that doesn't show its slot yet** has no level in it: then nothing is begun, the change is at once, and the level shows what is current when it comes.
- **What is begun has a component of the router's around the page,** without tags, for three things. It gives the page its props and follows them, as only the query may change later. It has the `errorScope` with the page's `failed`, so that the
  layouts stay when the page fails. (A page that fails while it is unseen ends at once: its `onUnmounted` comes before that of the page it would have replaced.) And it provides a `Router` of its own, which already stands at the next place: `router.place` of the app is still the old one, and a link or a key that reads `router.at(…)` would see the wrong page.
  Going somewhere by that one goes there in the app's.
- **Focus and scrolling** are set in that component's `onMounted`. It runs before the page's own (parents first), so a page that sets its focus itself has the last word. Who is writing in a field of a layout when the page changes, as in a search that goes along with
  each letter, keeps the focus: only the title is read out.
- **Not done:** after a page is loaded anew it is scrolled when its layout is there. Where a `late` part makes it longer only after that, it stands higher than it was.
- **On a page** the code for what is begun is behind a door of its own, `velvet/web/begun`. `velvet/web`'s half of the router (`browser/router.ts`, where `RouterProvider` is) imports it, so no app has to. `velvet/router` itself keeps to `velvet/core`.
- **On a server** the guards are a load of `RouterView`'s (`Moves.ask`), so the page waits for them as for any other, and what they said is sent to the page's script with the other loads' values (`ASKED`). Status, place and title go through the `History` (`answer`, `named`), which knows the request.
- **On a server** nothing is begun: a level shows its page plainly, `begins()` is only asked for.
- **A table's paths as texts**: `pathsOf(pages)` of `velvet/router` gives the path of every address the table answers, as its routes say them (`/books/:id`, `/files/:path*`): pages, also in layouts, and addresses that were. For tools that compare them with another list, as the packer does with the links an app tells the system; not `Entry.line`, which is the package's own. In Velt alone.
- **A window's stack** (`stack.velt`, in Velt alone: a page's script has none of it): a seat of a target that keeps pages gives all its levels, the ones under and the one that is seen, and the target shows each in a view of its own, of which one is seen (`Stack.levels`). A level is kept by the entry of the history it was last seen at (`KeptItem`): a layout stays while its pages change, so that is not where it was first shown. Coming back to that entry shows it again in place of beginning something; what is ahead of where one is, is given no more, and so ends. `inject(router)` of a level that is under stands where the level stood (`KeptRouter`), with all in it. `beforeLeave` is asked only when the level's entry ends, which its own router decides (`Going`: the routers note how a change goes, as `moves.ts` doesn't say it and a word there is one that a page's script pays for); a level in which something isn't saved isn't dropped beyond `keep`. With `keep` 0 none is kept: then a push ends what is seen, which is asked as on a page (the common apps run in a window so, one text of steps for both). `seen(r)` of `velvet/native/router` says whether a page is seen or under. **Not there yet:** loads of a page that is under are asked anew at once, not when it is seen again; a new page's beginning doesn't get the focus; and what is begun can't change its place in a window, which is why every level has a view around it, also the only one.

## Traps

- **The next page is begun before the old one ends,** as the old one stays until the next one's data is there: the exception to rule 4 of the README. `Out.begins()` in `velvet/core` is for that, as said above.
- At the change: the old one's cleanups and `onUnmounted`, the new one in its place, its `onMounted`. One that is given up unshown has its loads aborted, its cleanups and its `onUnmounted` run, or a timer from its setup would
  stay; its `onMounted` never runs. `visits.steps` has a step for each, and one for a load that fails.
- With the router, `pages.steps` changes in a few lines (`books gone` after `book 7`). That is agreed; it is every target's file, so change it when the router is in it on all of them.
- Nothing may hold what holds it: a server's request has no end that would take a ring apart. `Moves` has the seats only where they stay, and a `Seat` and `Moves.end()` let go.
- `beforeLeave` is asked when a level ends; not for another query or `#id`, where nobody leaves. It is asked where one was: after a browser's back `Moves` goes forward again first, and its history says by how many steps (`listen`), and whether it will be heard at all (`go`).
- The history may be ahead of the page: the browser went, and the change that comes of it still asks or loads. `Steps` counts by how many. Whatever ends a change without showing it brings the history back, and nothing is written into it while it is away or on its way: a browser goes a moment after it was told.
- **A browser's history:** `go() === true` promises that `listen` tells of it, and a change waits for that without an end. A browser says nothing when there is no such entry, so `address.ts` knows its first and its last one; it forgets a `go` that is followed by another in the same turn, so it is told one at a time; a button of the browser's may come between. After some 200 entries in half a minute Chromium takes no more.
- What an `afterEach` asks for begins when all have been told, and is overtaken by what was asked for since.
- **Touched the order of a change? Run `tests/chance.test.velt` with a hundred times as many:** it found what two careful readers didn't.
- `route`, `page` and `pages` run when a module is loaded, and all requests share what they give: nothing in it may change, be counted or be a signal.
- `decodeURIComponent` throws. An address comes from anybody.
- A `:rest*` that begins with "/" would make `//host` of the route `/:path*`: `Place.of` throws.
- A browser's back can't be stopped: the address has changed when one hears of it. So go forward again, ask, and then back once more, without anybody else hearing of these.
- `scrollRestoration` is the browser's until it is set to `manual`; then a page that is loaded anew has to scroll by itself, too.
- `beforeunload` is only listened to while something is unsaved: a page that always listens isn't kept by a browser for a quick back.
- Two loads with the same key are one, also of a page that goes and one that comes.
- In Velt: `found.match<Child>({ … })` when an arm gives a `Child`; `oneOf<"a" | "b">("a", "b")`; an abstract method has no type parameters, and neither has a rest parameter one that decides it.
