// Who ends what: each component and each region of the page owns the effects made in it.

import { Effect } from "./signal";

export class Owner {
  private ends: (() => void)[] | null = null;
  private effects: (() => void)[] | null = null;
  private inner: Set<Owner> | null = null;
  provided: Map<unknown, unknown> | null = null;
  /** Of an error scope: who takes the errors of what is in it. */
  fails: ((e: unknown) => void) | null = null;
  readonly depth: number;
  /** Set where something is begun that isn't shown yet (begun.ts). */
  begun: { mounted(run: () => void): void; load(there: () => boolean): void; look(): void } | null = null;
  active = true;
  /** Of an app: what its loads ask now (data.ts). */
  asked: Map<string, any> | null = null;
  /** Of an app: the element it was started in. */
  root: HTMLElement | null = null;
  constructor(readonly outer: Owner | null) {
    this.depth = outer === null ? 0 : outer.depth + 1;
  }

  /** Known to those above only when there is something to end. */
  private linked = false;
  private link(): void {
    if (this.linked || this.outer === null) return;
    this.linked = true;
    (this.outer.inner ??= new Set()).add(this);
    this.outer.link();
  }

  onEnd(run: () => void): void {
    this.link();
    (this.ends ??= []).push(run);
  }

  /** The whole app's. */
  get app(): Owner {
    let o: Owner = this;
    while (o.outer !== null) o = o.outer;
    return o;
  }

  /** The nearest thing around that was begun by itself. */
  get within(): Owner["begun"] {
    for (let o: Owner | null = this; o !== null; o = o.outer) if (o.begun !== null) return o.begun;
    return null;
  }

  /** An effect's end: before those of `onEnd`. */
  onEffectEnd(run: () => void): void {
    this.link();
    (this.effects ??= []).push(run);
  }

  end(): void {
    this.outer?.inner?.delete(this);
    this.close();
  }

  private close(): void {
    if (!this.active) return;
    this.active = false;
    const { effects, ends, inner } = this;
    this.effects = this.inner = this.ends = null;
    for (const o of [...(inner ?? [])].reverse()) o.close();
    // One that fails keeps none of the others from ending.
    for (const run of [...(effects ?? []).reverse(), ...(ends ?? []).reverse()]) {
      try {
        run();
      } catch (e) {
        reportError(e);
      }
    }
  }
}

export let owner: Owner = new Owner(null);
export function owned<T>(by: Owner, run: () => T): T {
  const outer = owner;
  owner = by;
  try {
    return run();
  } finally {
    owner = outer;
  }
}

/** Whether a server's elements are taken over now. */
export let taking = false;
/** `run`, over what a server wrote when `found`. */
export function takeover<T>(found: boolean, run: () => T): T {
  // (A setup may start another app, over a server's page of its own or in an empty place.)
  const outer = taking;
  taking = found;
  try {
    return run();
  } finally {
    taking = outer;
  }
}

export function effect(run: () => void): void {
  const by = owner;
  const e = new Effect(() => owned(by, run), by.depth);
  by.onEnd(() => e.end());
}
