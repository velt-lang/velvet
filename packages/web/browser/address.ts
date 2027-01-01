// web: where a page's router keeps the addresses: the browser's own history. Each entry of this app's has its number in the history's state, so that one
// knows by how many steps the browser went, and whether an entry before this one is the app's.

import { History } from "velvet/router/page";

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
    return (this.under(pathname) ?? `/${pathname}`) + search + hash;
  }
  get canGoBack(): boolean {
    return this.at > 0;
  }
  push(address: string): void {
    history.pushState(stateOf(++this.at), "", this.href(address));
    this.forget();
  }
  replace(address: string): void {
    history.replaceState(stateOf(this.at), "", this.href(address));
  }
  go(by: number): boolean {
    by = Math.trunc(by);
    const to = this.due.reduce((a, b) => a + b, this.at) + by;
    if (!(to <= this.last) || by === 0) return false;
    // (Before the first one is where one came from: the browser leaves. Not in the middle of other steps, which it would forget.)
    if (to < 0) {
      if (this.due.length === 0) history.go(by);
      return false;
    }
    if (this.due.push(by) === 1) history.go(by);
    return true;
  }
  listen(run: (address: string, by: number) => void): () => void {
    const gone = (): void => {
      let to = numberOf(history.state);
      // (A plain `<a href="#notes">`, or a script of somebody else's: a new entry.)
      const made = to === null;
      if (to === null) history.replaceState(stateOf((to = this.at + 1)), "");
      const by = to - this.at;
      this.at = to;
      // (One of the browser's buttons may have come between and taken its place: whoever wanted to be elsewhere sees where it is, and asks again.)
      this.due.shift();
      if (this.due.length > 0) history.go(this.due[0]);
      if (made) this.forget();
      run(this.address, by);
    };
    addEventListener("popstate", gone);
    return () => removeEventListener("popstate", gone);
  }
  href(address: string): string {
    return this.base + address;
  }
  own(address: string): string | null {
    const { origin } = location;
    if (address.startsWith("/")) return this.under(address) ?? address;
    // (What only begins as ours does, "https://app.example.org" for "https://app.example", has no "/" there.)
    return address.startsWith(origin) ? this.under(address.slice(origin.length) || "/") : null;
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
  private under(path: string): string | null {
    const { base } = this, rest = path.slice(base.length);
    return path.startsWith(base) && (rest === "" || /^[/?#]/.test(rest)) ? (rest.startsWith("/") ? rest : `/${rest}`) : null;
  }
}

const KEY = "velvet", KEPT = "velvet scrolled ";
/** What another load of this tab's page left, of this app and no other of the same origin: the last entry, and how far each was scrolled. */
function kept(base: string, at: number): [last: number, Map<number, [number, number]>] {
  try {
    const [last, ...scrolled] = JSON.parse(sessionStorage.getItem(KEPT + base)!);
    return [Math.max(last, at), new Map(scrolled)];
  } catch {
    return [at, new Map()];
  }
}
const stateOf = (at: number): object => ({ ...(typeof history.state === "object" ? history.state : null), [KEY]: at });
const numberOf = (state: any): number | null => (typeof state?.[KEY] === "number" ? state[KEY] : null);
