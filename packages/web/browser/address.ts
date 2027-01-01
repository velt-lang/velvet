// web: where a page's router keeps the addresses: the browser's own history. Each entry of this app's has its number in the history's state, so that one
// knows by how many steps the browser went, and whether an entry before this one is the app's.

import { History } from "velvet/router/page";

export class BrowserHistory extends History {
  /** The entry that the browser is at. It keeps the number: a page that is loaded anew finds its own. */
  at: number = numberOf(history.state) ?? 0;
  /** How far each entry's page was scrolled when it was left. */
  readonly scrolled: Map<number, [x: number, y: number]> = new Map();

  /** `base`: what the app lies under, "/shop"; "": nothing. */
  constructor(private readonly base: string) {
    super();
    if (numberOf(history.state) === null) history.replaceState(stateOf(0), "");
    else this.scrolled = kept();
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
  go(by: number): void {
    history.go(by);
  }
  listen(run: (address: string, by: number) => void): () => void {
    const gone = (): void => {
      let to = numberOf(history.state);
      // (A plain `<a href="#notes">`, or a script of somebody else's: a new entry.)
      const made = to === null;
      if (to === null) history.replaceState(stateOf((to = this.at + 1)), "");
      const by = to - this.at;
      this.at = to;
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
      sessionStorage.setItem(KEPT, JSON.stringify([...this.scrolled]));
    } catch {
      // (No storage here: then a page that is loaded anew begins at its top.)
    }
  }
  /** What was ahead is gone: another entry has its number. */
  private forget(): void {
    for (const n of this.scrolled.keys()) if (n >= this.at) this.scrolled.delete(n);
  }
  private under(path: string): string | null {
    const { base } = this, rest = path.slice(base.length);
    return path.startsWith(base) && (rest === "" || /^[/?#]/.test(rest)) ? (rest.startsWith("/") ? rest : `/${rest}`) : null;
  }
}

const KEY = "velvet", KEPT = "velvet scrolled";
function kept(): Map<number, [number, number]> {
  try {
    return new Map(JSON.parse(sessionStorage.getItem(KEPT) ?? "[]"));
  } catch {
    return new Map();
  }
}
const stateOf = (at: number): object => ({ ...(typeof history.state === "object" ? history.state : null), [KEY]: at });
const numberOf = (state: any): number | null => (typeof state?.[KEY] === "number" ? state[KEY] : null);
