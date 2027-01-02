// velvet/router: `History`, where the addresses are kept that one was at: a browser's own, a request's, a window's stack.

/** What a target writes. `Router` alone calls it. */
export abstract class History {
  /** Where it is now, without `base`: "/books/7?page=2". */
  abstract get address(): string;
  /** Whether back leads to a page of this app. */
  abstract get canGoBack(): boolean;
  abstract push(address: string): void;
  abstract replace(address: string): void;
  /** `by` steps, back when it is less than 0. True: `listen` will tell of it, at once or later. False: there is no such entry, or it leads out of the app. */
  abstract go(by: number): boolean;
  /**
   * The address is another one already: the browser's buttons, a phone's back, a link from outside, and after `go`. `by`: how many steps, less than 0 for
   * back. What is returned ends it.
   */
  abstract listen(run: (address: string, by: number) => void): () => void;
  /** An address from outside as this app's own: without its origin and `base`. Null: it is somebody else's. */
  own(address: string): string | null {
    return address;
  }
  /** How a link names it: with `base` in front. */
  abstract href(address: string): string;
  /** For a server: 404 for a page that is missing, 303 or 308 with the address one is sent to. Elsewhere nothing. */
  answer(status: number, to: string | null): void {}
  /** For a server: the title of the page that is shown. Elsewhere nothing. */
  named(title: string): void {}
}

/** In memory, for windows, phones and tests: `new MemoryHistory("/books")`. Going somewhere after going back forgets what was ahead, as a browser does. */
export class MemoryHistory extends History {
  #all: string[];
  #now: number = 0;
  #heard: ((address: string, by: number) => void)[] = [];

  constructor(start: string = "/") {
    super();
    this.#all = [start];
  }
  get address(): string {
    return this.#all[this.#now];
  }
  get canGoBack(): boolean {
    return this.#now > 0;
  }
  push(address: string): void {
    this.#all = [...this.#all.slice(0, this.#now + 1), address];
    this.#now += 1;
  }
  replace(address: string): void {
    this.#all[this.#now] = address;
  }
  /** At once. Beyond either end it does nothing, and nobody hears of it. */
  go(by: number): boolean {
    const to = this.#now + Math.trunc(by);
    // (Asked so that what is no number is beyond the ends too.)
    if (!(to >= 0 && to < this.#all.length) || to === this.#now) {
      return false;
    }
    const steps = to - this.#now;
    this.#now = to;
    for (const run of [...this.#heard]) {
      run(this.address, steps);
    }
    return true;
  }
  listen(run: (address: string, by: number) => void): () => void {
    // (A function of its own, so that the same one may listen twice and end once.)
    const one = (address: string, by: number): void => run(address, by);
    this.#heard = [...this.#heard, one];
    return () => {
      this.#heard = this.#heard.filter((x) => x !== one);
    };
  }
  href(address: string): string {
    return address;
  }
}
