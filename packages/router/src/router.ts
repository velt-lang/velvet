// velvet/router: `Router`, where one is and how one gets elsewhere.

import { defineInjectable, onCleanup, Signal } from "velvet/core";
import type { Child, Injectable } from "velvet/core";
import type { Guard, Move } from "./guard";
import type { Leaving, Moves } from "./moves";
import { placeOf } from "./resolve";
import type { At, Place, Route } from "./route";
import { nearest, type Spot } from "./spot";

/**
 * One for each request, page or window: `inject(router)`. Its getters are followed, so who reads one in a render or an effect hears of a change.
 *
 * A change goes so: `beforeLeave`, `beforeEach`, the page's `beforeEnter`, in turn. Then the setups of all levels that are new run in one go, so what they load is asked
 * for together. The old page stays until all is there that isn't `late`, and `pending` is true; then the address and the page change at once,
 * and only from the outermost level on that is another one: those further out stay. What goes ends then, after the setups of what is new. Then `afterEach`, the title, the focus and the
 * scrolling. A second change takes the place of one that is still under way. A guard that sends elsewhere, where a guard sends elsewhere …: after ten of them it is an error
 * that names the last two places.
 *
 * So for a moment both pages live, and the new one is begun before it is sure to be shown. What only one may have, a key, a sound, the title of a window, it takes in `onMounted`, which comes after
 * the end of the old one, and not in its setup. (`title` here may be set at any time: it counts from when the page is shown.)
 * At the change itself: the old one's cleanups and its `onUnmounted`, the new one in its place, its `onMounted`.
 *
 * A page that is given up before it was shown, since another change came first or its setup failed, ends as any other: its loads are aborted, its cleanups and its `onUnmounted` run, its
 * `onMounted` never. A load that fails gives up nothing by itself: the page is shown with what it has for that, or else its `failed`.
 *
 * What a component asks for in its setup, `beforeLeave`, `beforeEach`, `afterEach`, ends with it, as its effects do. Asked for elsewhere it lasts until what is returned is called. On a server
 * nobody leaves: they are never run there, but for the guards.
 */
export class Router {
  readonly #moves: Moves;
  /** Where it stands until what it is given to is shown. */
  readonly #ahead: Signal<Spot | null>;

  /** (This package only: `createRouter` and a target's `RouterProvider` make it.) */
  constructor(moves: Moves, ahead: Spot | null = null) {
    this.#moves = moves;
    this.#ahead = new Signal<Spot | null>(ahead, moves.half.stays);
  }
  /** (This package only.) */
  spot(): Spot {
    return this.#ahead.value ?? this.#moves.now.value;
  }
  /** (This package only.) The app is where this one stood. */
  shown(): void {
    this.#ahead.value = null;
  }
  /** (This package only.) */
  get moves(): Moves {
    return this.#moves;
  }

  /** Where one is. */
  get place(): Place {
    return this.spot().place;
  }
  /** What the page at `route` is given, when that is the one that is shown: `router.at(book)?.params.id`. For what stands outside of it. */
  at<A, Q>(route: Route<A, Q>): At<A, Q> | null {
    const { found, at } = this.spot();
    return found.route === (route as any) ? (at as At<A, Q>) : null;
  }
  /** Whether it is this place; `within`: or one whose path goes on from it. (The query doesn't count.) */
  isAt(place: Place, within: boolean = false): boolean {
    const [here, there] = [pathOf(this.place), pathOf(place)];
    return here === there || within && here.startsWith(there === "/" ? "/" : `${there}/`);
  }
  /** A change is under way: a guard is waited for, or something that a new level loads and that isn't `late`. For a bar at the top, say. */
  get pending(): boolean {
    return this.#moves.under.value;
  }

  /** The page's title. A page may set it when it knows it, `router.title = book.title`; the next page has its own again. */
  get title(): string {
    const spot = this.spot();
    return spot.title.value ?? spot.usual;
  }
  set title(title: string) {
    this.spot().title.value = title;
    this.#moves.history.named(title);
  }

  /** Goes there; where one is already nothing happens. As a handler: `onClick={() => r.push(home.to())}`. An error in a guard is for the error scope around the pages. */
  push(to: Place): void {
    this.go(to, false, false);
  }
  /** (For a target's `Link`.) `still`: the page stays scrolled as it is. */
  go(to: Place, replace: boolean, still: boolean): void {
    this.#moves.go(to.href, replace ? "replace" : "push", still);
  }
  /** The same, in the place of the page one is at: back leads past it. */
  replace(to: Place): void {
    this.go(to, true, false);
  }
  /** When no change is under way any more, whoever began it: then `place` says whether one got there. For tests, and after a form. */
  settled(): Promise<void> {
    return this.#moves.settled();
  }
  back(): void {
    this.#moves.step(-1);
  }
  forward(): void {
    this.#moves.step(1);
  }
  get canGoBack(): boolean {
    // (Followed: it may be another one when the place is.)
    const _ = this.#moves.now.value;
    return this.#moves.history.canGoBack;
  }

  /** For what a page finds out in its setup or its render: `book === null ? router.missing() : …`. It shows the table's `missing`; a server answers 404. */
  missing(): Child {
    this.#moves.history.answer(404, null);
    return this.lost();
  }
  /** (This package only.) What says that there is no such page: the nearest layout's, else the table's. */
  lost(): Child {
    const { half, all: { options } } = this.#moves;
    const { levels } = this.spot();
    const missing: any = nearest(levels, levels.length - 2, "missing");
    if (missing !== undefined) {
      return half.says(missing());
    }
    return options.missing === undefined ? null : half.tag(options.missing, {});
  }
  /** The same way: shows nothing, and goes there with `replace`; a server answers 303. Both are too late for a server's status in a `late` part. */
  redirect(to: Place): Child {
    const { half, history } = this.#moves;
    if (half.stays) {
      // (Not in the render that asks for it: what is next begins outside of one.)
      void Promise.resolve().then(() => this.replace(to));
    } else {
      history.answer(303, to.href);
    }
    return null;
  }

  /**
   * An address from outside, "/books/7" or a whole one of this app; null when no page has it. It is safe to give it what stands in the query, as for "back to where one was
   * before signing in": another origin or scheme, "//host", "/\host", a control character or anything else that a browser would take out of the app is null.
   * (`ownPath` of `velvet/core` says what is the app's own.)
   */
  resolve(address: string): Place | null {
    const own = this.#moves.history.own(address);
    return own === null ? null : placeOf(this.#moves.all.table.reach(own));
  }

  /**
   * Something here isn't saved: `r.beforeLeave(() => form.changed, () => ask("Leave without saving?"))` in the setup. `unsaved` is asked at each change; when it says
   * true, `may` is asked and waited for. When the window or the browser's tab is closed only `unsaved` can be asked: the browser then puts its own question, a
   * window waits for `may`. What is returned ends it earlier.
   */
  beforeLeave(unsaved: () => boolean, may: () => boolean | Promise<boolean>): () => void {
    const { leaving, half } = this.#moves;
    return added<Leaving>(leaving, { unsaved: () => unsaved(), may: () => may() }, half.stays);
  }
  /** For every change but a page's first, when it takes over what a server wrote: there they have run on the server. What is returned ends it earlier. */
  beforeEach(guard: Guard<Move>): () => void {
    const { before, half } = this.#moves;
    // (A function of its own, so that the same one may be there twice and end once.)
    return added<Guard<Move>>(before, (to, stores) => guard(to, stores), half.stays);
  }
  afterEach(run: (move: Move) => void): () => void {
    const { after, half } = this.#moves;
    return added<(move: Move) => void>(after, (move) => run(move), half.stays);
  }
}

/** A target's `RouterProvider` provides it; without one `inject(router)` throws and says so. */
export const router: Injectable<Router> = defineInjectable<Router>("router");

/**
 * `one` is there until what is returned is called, or what asks for it now ends. (`stays` false: on a server nothing does, and requests don't meet at the
 * graph for it.)
 */
function added<T>(all: Signal<readonly T[]>, one: T, stays: boolean): () => void {
  all.value = [...all.peek(), one];
  const end = (): void => {
    all.value = all.peek().filter((x) => x !== one);
  };
  if (stays) {
    onCleanup(end);
  }
  return end;
}

/** Without what stands after the path. */
function pathOf({ href }: Place): string {
  // (No regular expression: each link on a server asks it, and Velt compiles one anew each time.)
  const [at, id] = [href.indexOf("?"), href.indexOf("#")];
  const end = at < 0 || id >= 0 && id < at ? id : at;
  return end < 0 ? href : href.slice(0, end);
}
