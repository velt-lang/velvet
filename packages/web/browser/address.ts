// web: where a page's router keeps the addresses: the browser's own history. Each entry of this app's has its number in the history's state, so that one
// knows by how many steps the browser went, and whether an entry before this one is the app's.

import { History, inBase, ownIn } from "velvet/router/page";

export class BrowserHistory extends History {
  /** The entry that the browser is at. It keeps the number: a page that is loaded anew finds its own. */
  at: number = numberOf(history.state) ?? 0;
  /**
   * What it was told to go and hasn't yet, each by so many steps. A browser goes a moment later, and forgets a step when it is told the next one before
   * that: so it is told one at a time.
   */
  private due: number[] = [];
  /** The last one that forward leads to. */
  private last: number = this.at;
  /**
   * The app's address, and whether it is a new entry, while the browser refuses it: Safari throws past 100 changes in 30 seconds, Chrome drops them past 200
   * in 10 without a word, steps too. The app stays where it is, and the last address is written once the browser takes changes again.
   */
  private owed: string | null = null;
  /** The entry one is at was never written. */
  private made: boolean = false;
  /** Tries again, or gives up a step that hasn't come. */
  private timer: number | undefined;
  private run!: (address: string, by: number) => void;
  /** How far each entry's page was scrolled when it was left. */
  readonly scrolled: Map<number, [x: number, y: number]> = new Map();

  /** `base`: what the app lies under, "/shop"; "": nothing. */
  constructor(private readonly base: string) {
    super();
    if (numberOf(history.state) === null) history.replaceState(stateOf(0), "");
    else [this.last, this.scrolled] = kept(base, this.at);
  }
  get address(): string {
    const { pathname, search, hash } = location;
    // (One that isn't under `base` is none of the app's: its table hasn't it either.)
    return this.owed ?? (inBase(this.base, pathname) ?? `/${pathname}`) + search + hash;
  }
  get canGoBack(): boolean {
    return this.at > 0;
  }
  push(address: string): void {
    // (Several that are refused are one entry.)
    if (!this.made) this.at++;
    this.made = true;
    this.replace(address);
    this.forget();
  }
  replace(address: string): void {
    // (While one is owed the browser isn't asked again for each letter that somebody writes.)
    if (this.owed === null) this.write(address);
    else this.owed = address;
  }
  private write(address: string): void {
    const to = this.href(address);
    try {
      history[this.made ? "pushState" : "replaceState"](stateOf(this.at), "", to);
    } catch {}
    if (numberOf(history.state) === this.at && new URL(to, location.href).href === location.href) this.settled();
    else {
      this.owed = address;
      this.timer = setTimeout(() => this.write(this.owed!), AGAIN);
    }
  }
  /** Nothing is owed or waited for. */
  private settled(): void {
    clearTimeout(this.timer);
    this.owed = null;
    this.made = false;
  }
  private step(by: number): void {
    // (From an entry that was never written back to where the browser is: no step at all.)
    if (this.made) by++;
    clearTimeout(this.timer);
    this.timer = setTimeout(this.gone, by && AGAIN);
    if (by) history.go(by);
  }
  go(by: number): boolean {
    by = Math.trunc(by);
    const to = this.due.reduce((a, b) => a + b, this.at) + by;
    if (!(to <= this.last) || by === 0) return false;
    // (Before the first one is where one came from: the browser leaves. Not in the middle of other steps, which it would forget.)
    if (to < 0) {
      if (!this.due[0]) history.go(by);
      return false;
    }
    if (this.due.push(by) === 1) this.step(by);
    return true;
  }
  listen(run: (address: string, by: number) => void): () => void {
    this.run = run;
    addEventListener("popstate", this.gone);
    return () => {
      removeEventListener("popstate", this.gone);
      this.settled();
    };
  }
  /** The browser went, or never did. */
  private gone = (): void => {
    const { at, due, made } = this;
    this.settled();
    let to = numberOf(history.state);
    // (The browser's own back from an entry that was never written went one too far.)
    if (made && !due[0] && to === at - 2) return this.step(1);
    // (A plain `<a href="#notes">`, or a script of somebody else's: a new entry.)
    const other = to === null;
    if (to === null) history.replaceState(stateOf((to = at + 1)), "");
    this.at = to;
    // (One of the browser's buttons may have come between and taken its place: whoever wanted to be elsewhere sees where it is, and asks again.)
    due.shift();
    if (due[0]) this.step(due[0]);
    if (other) this.forget();
    this.run(this.address, to - at);
  };
  href(address: string): string {
    return this.base + address;
  }
  own(address: string): string | null {
    return ownIn(location.origin, this.base, address);
  }
  /** For a page that is loaded anew. */
  keep(): void {
    try {
      sessionStorage.setItem(KEPT + this.base, JSON.stringify([this.last, ...this.scrolled]));
    } catch {
      // (No storage here: then a page that is loaded anew begins at its top, and `forward()` leads nowhere.)
    }
  }
  /** What was ahead is gone: another entry has its number. */
  private forget(): void {
    this.last = this.at;
    for (const n of this.scrolled.keys()) if (n >= this.at) this.scrolled.delete(n);
  }
}

const KEPT = "velvet ";
/** So long (ms) until a refused change is tried again, and until a step that hasn't come never will. (A try that fails counts against the browser's limit too.) */
const AGAIN = 1000;
/** What another load of this tab's page left, of this app and no other of the same origin: the last entry, and how far each was scrolled. */
function kept(base: string, at: number): [last: number, Map<number, [number, number]>] {
  try {
    const [last, ...scrolled] = JSON.parse(sessionStorage.getItem(KEPT + base)!);
    return [Math.max(last, at), new Map(scrolled)];
  } catch {
    return [at, new Map()];
  }
}
const stateOf = (at: number): object => ({ ...history.state, velvet: at });
const numberOf = (state: any): number | null => (typeof state?.velvet === "number" ? state.velvet : null);
