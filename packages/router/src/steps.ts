// router (internal): `Steps`, where the history is beside the page that is shown. It may be ahead: a browser went by itself, and the change that comes of
// it still asks or loads. And it may be on its way: a browser goes a moment after it was told. Nothing may be written into it then.

import type { History } from "./history";

export class Steps {
  readonly #history: History;
  /** So many steps it is away from the page that is shown. */
  #off: number = 0;
  /** What it was told to do and hasn't told of yet: whether a change comes of it. */
  #sent: boolean[] = [];
  /** Who waits until it has told of all. */
  #waits: (() => void)[] = [];

  constructor(history: History) {
    this.#history = history;
  }

  get off(): number {
    return this.#off;
  }
  /** Whether it will stay so many steps away from the page that is shown. */
  isAt(off: number): boolean {
    return this.#off === off && !this.goes;
  }
  /** Whether it was told something and hasn't told of it yet. */
  get goes(): boolean {
    return this.#sent.length > 0;
  }

  /** The page where it is now is the one that is shown. */
  shown(): void {
    this.#off = 0;
  }
  /** No change comes of what it still has to tell: another one came first. */
  overtaken(): void {
    this.#sent = this.#sent.map(() => false);
  }

  /** `begins`: a change comes of it. False: it has no such entry, and tells of nothing. */
  send(by: number, begins: boolean): boolean {
    this.#sent = [...this.#sent, begins];
    const will = this.#history.go(by);
    if (!will) {
      this.#sent = this.#sent.slice(0, -1);
    }
    return will;
  }

  /** It went by `by`. Whether a change comes of it. */
  heard(by: number): boolean {
    const begins = this.#sent.length === 0 || this.#sent[0];
    this.#sent = this.#sent.slice(1);
    this.#off += by;
    return begins;
  }
  /** After `heard`, and what came of it. */
  rest(): void {
    if (!this.goes) {
      const all = this.#waits;
      this.#waits = [];
      for (const done of all) {
        done();
      }
    }
  }

  /** Until it is so many steps away from the page that is shown, or `wanted` says that nobody wants it there any more; at once where it is. */
  async walk(off: number, wanted: () => boolean): Promise<void> {
    while (wanted() && !this.isAt(off)) {
      if (!this.goes) {
        const will = this.send(off - this.#off, false);
        // (It has no such entry any more: then it stays, and the address is written over this one.)
        this.#off = will ? this.#off : off;
      }
      if (this.goes) {
        await new Promise<void>((done) => {
          this.#waits.push(done);
        });
      }
    }
  }
}
