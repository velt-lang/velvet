// Who ends what: each component and each region of the page owns the effects made in it.

import { Effect } from "./signal";

/** What the server's page brought: loaded values, and the keys still on their way. */
interface Page {
  data: Record<string, unknown>;
  wait?: Record<string, number>;
  /** Loads that failed on the server. */
  failed?: Record<string, string>;
  /** Puts late content in its place (the server's inline script). */
  late?: (id: number | string) => void;
  /** While the server's elements are taken over. */
  taking?: boolean;
}
export const page: Page = ((globalThis as any).__ui ??= { data: {} });

export class Owner {
  private ends: (() => void)[] | null = null;
  private effects: (() => void)[] | null = null;
  private inner: Set<Owner> | null = null;
  provided: Map<unknown, unknown> | null = null;
  readonly depth: number;
  /** Set where something is begun that isn't shown yet (begun.ts). */
  begun: { mounted(run: () => void): void; load(there: () => boolean): void; look(): void } | null = null;
  active = true;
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

export function effect(run: () => void): void {
  const by = owner;
  const e = new Effect(() => owned(by, run), by.depth);
  by.onEnd(() => e.end());
}

/** Resolvers of the values the server still sends, by key. */
export const waiting = new Map<string, { took(): boolean }>();
export function arrived(): void {
  for (const [key, loaded] of waiting) {
    if (loaded.took()) waiting.delete(key);
  }
}
export function take(key: string): unknown {
  const value = page.data[key];
  delete page.data[key];
  delete page.wait?.[key];
  return value;
}

