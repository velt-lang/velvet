// web: what a page's router does when the next page is in its place: the title, for the ears too, the focus, and how far it is scrolled. The browser does
// all of this when it loads a page, so a page that changes by itself has to.

import { idOf, type Move } from "velvet/router/page";
import type { BrowserHistory } from "./address";
import type { N } from "velvet/core/page/part";

export class Arrival {
  /** The entry of the history whose page is on the screen. */
  private shown: number;
  /** What a screen reader reads out: the title, when the page is another one. */
  private says: HTMLElement | null = null;

  /** `title`: of the page that is shown. */
  constructor(private readonly of: BrowserHistory, private readonly title: () => string) {
    this.shown = of.at;
    history.scrollRestoration = "manual";
    addEventListener("pagehide", this.keep);
  }
  end(): void {
    this.keep();
    removeEventListener("pagehide", this.keep);
    history.scrollRestoration = "auto";
    this.says?.remove();
  }
  private keep = (): void => {
    this.leaves();
    this.of.keep();
  };
  leaves(): void {
    this.of.scrolled.set(this.shown, [scrollX, scrollY]);
  }

  /** `level`: the first and the last node of what is new; null: only the query or the `#id` is. */
  arrives({ to, from, way }: Move, level: { first: N; last: N } | null, still: boolean): void {
    this.shown = this.of.at;
    const back = this.of.scrolled.get(this.shown), [path, id] = to.href.split("#");
    // (Another query alone moves nothing.)
    const moves = level !== null || from?.href.split("#")[0] === path;
    if (way !== "start" && level !== null) {
      focus(level);
      this.say(this.title());
    }
    if (still || !moves) return;
    if (way !== "push" && way !== "replace" && back !== undefined) scrollTo(...back);
    else if (id !== undefined) document.getElementById(idOf(id))?.scrollIntoView();
    else if (way !== "start") scrollTo(0, 0);
  }

  private say(title: string): void {
    if (this.says === null) {
      this.says = document.body.appendChild(document.createElement("div"));
      this.says.setAttribute("aria-live", "assertive");
      this.says.setAttribute("aria-atomic", "true");
      // (Seen by nobody, and no reason to scroll. In one line: some readers run words together that stand below each other.)
      this.says.style.cssText = "position:fixed;clip-path:inset(50%);white-space:nowrap";
    }
    this.says.textContent = title;
  }
}

/**
 * To what has `autofocus` in the level, else to its first element: reading and the next Tab go on from there. Who is writing in a field that stays, a search in a
 * layout, goes on writing.
 */
function focus({ first, last }: { first: Node; last: Node }): void {
  if (document.activeElement?.matches(":read-write")) return;
  let begin: HTMLElement | null = null;
  for (let n: Node | null = first; n !== null; n = n === last ? null : n.nextSibling) {
    if (!(n instanceof HTMLElement)) continue;
    begin ??= n;
    const wants = n.matches("[autofocus]") ? n : n.querySelector<HTMLElement>("[autofocus]");
    if (wants !== null) {
      wants.focus({ preventScroll: true });
      return;
    }
  }
  if (begin === null) return;
  begin.focus({ preventScroll: true });
  if (document.activeElement === begin) return;
  // (Not for the keyboard's order, and without the ring that says so.)
  begin.tabIndex = -1;
  begin.style.outline = "none";
  begin.focus({ preventScroll: true });
}
