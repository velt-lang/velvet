// What is begun before it is shown: made beside the page, and moved into its place. The rules are in packages/core/src/begun.velt.

import { DEV } from "./dev";
import { begun } from "./cx";
import { onError, told } from "./scopes";
import { owned, Owner, taking } from "./owner";
import { Part, removeNodes, Self, type N } from "./part";
import { part } from "./place-part";
import { Cursor } from "./cursor";
import { build, readerNow, Effect, Signal, unread } from "./signal";

export class Begun extends Self {
  /** (For apps alone: what is shown.) */
  declare readonly __part: true;
  private own: Owner;
  private aside: Node | null = null;
  private inner: Part | null = null;
  private failed: { error: unknown } | null = null;
  private is = new Signal(false);
  private shown = false;
  /** Whether each load has its answer, and what waits to be mounted. */
  private loads: (() => boolean)[] = [];
  private mounts: (() => void)[] = [];

  constructor(private child: unknown, private by: Owner) {
    super();
    this.own = new Owner(by);
    this.own.begun = {
      mounted: (run) => (this.shown ? queueMicrotask(run) : void this.mounts.push(run)),
      load: (there) => void this.loads.push(there),
      look: () => this.look(),
    };
    this.own.onEnd(() => {});
    onError(this.own, (e) => this.fail(e));
    if (taking !== null) {
      // The server's elements are there: made when it is written, over them.
      this.is.value = true;
      return;
    }
    this.aside = document.createDocumentFragment();
    try {
      this.inner = this.make(new Cursor(this.aside, null, false));
    } catch (error) {
      this.fail(error);
    }
    this.look();
  }

  get ready(): boolean {
    return this.is.value;
  }

  private make(at: Cursor): Part {
    return build(() => owned(this.own, () => part(this.child, at)));
  }
  private look(): void {
    // (Given up, its loads end and look again: it isn't ready by that.)
    if (this.own.active && !unread(() => this.is.value) && this.loads.every((there) => there())) this.is.value = true;
  }
  private fail(error: unknown): void {
    if (this.shown) {
      if (!told(this.by, error)) throw error;
      return;
    }
    this.failed ??= { error };
    this.own.end();
    this.is.value = true;
  }

  place(at: Cursor): Part {
    if (this.failed !== null) throw this.failed.error;
    // It lives once, in one place.
    if (this.shown || !this.own.active) return part(null, at);
    this.shown = true;
    if (this.aside === null) this.inner = this.make(at);
    else at.put(this.aside);
    this.aside = null;
    for (const run of this.mounts.splice(0)) queueMicrotask(run);
    return new BegunPart(this, this.inner!);
  }

  end(): void {
    this.own.end();
    if (!this.shown) this.inner?.end();
  }
}

class BegunPart extends Part {
  constructor(private of: Begun, private inner: Part) {
    super();
  }
  get first(): N {
    return this.inner.first;
  }
  get last(): N {
    return this.inner.last;
  }
  patch(v: unknown): boolean {
    return v === this.of;
  }
  end(): void {
    this.of.end();
    this.inner.end();
  }
}

begun.begin = (own, child) => {
  const who = readerNow();
  if (who instanceof Effect && who.renders) throw new Error(DEV ? "begins: something is begun in a handler, an effect or a setup, not in a render" : "begins");
  return new Begun(child, own);
};
