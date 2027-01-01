// What a component's setup is given in a page. Each name is a getter, so that a component costs only what it takes out. What only some pages need is
// no part of this: those names come with `uses`, which the transform writes into the files that have them (jsx.ts).

import type { Begun } from "./begun";
import { owned, Owner } from "./owner";
import { guarded } from "./scopes";
import { Computed, Effect, Signal, unread } from "./signal";
import { state } from "./state";

type Hook = () => unknown;
type Cleanups = (onCleanup: (end: () => void) => void) => void;

/** What begun.ts puts here when a page imports it, so that no other page has its code. */
export const begun: { begin: ((own: Owner, child: unknown) => Begun) | null } = { begin: null };

const signal = (value: any): any => (typeof value === "object" && value !== null && Object.getPrototypeOf(value) === Object.prototype ? state(value) : new Signal(value));
const computed = <T>(make: () => T): Computed<T> => new Computed(make);

export class Context {
  /** What stands around what it shows: an error scope. */
  around: ((render: () => unknown) => () => unknown) | null = null;
  /** For what a server sent in two parts: looks at where the component is taken over, and is given later how it is taken over anew. */
  halves: ((at: any) => ((again: (at: any) => void) => void) | null) | null = null;
  created: Hook[] = [];
  updated: Hook[] = [];

  constructor(readonly props: any, readonly own: Owner) {}

  get slots(): any {
    const { props } = this;
    return new Proxy({}, {
      get(_, name) {
        const named = props.slots?.[name];
        if (named !== undefined) return named;
        return name === "default" && props.children !== undefined ? () => props.children : undefined;
      },
    });
  }
  get signal(): <T>(value: T) => any {
    return signal;
  }
  get computed(): <T>(make: () => T) => Computed<T> {
    return computed;
  }
  get effect(): (run: Cleanups) => void {
    const { own } = this;
    return (run) => {
      let ends: (() => void)[] = [];
      const clean = () => { const now = ends; ends = []; for (const f of now) unread(f); };
      const e = new Effect(guarded(own, () => { clean(); owned(own, () => run((f) => ends.push(f))); }), own.depth);
      own.onEffectEnd(() => { e.end(); clean(); });
    };
  }
  get onCreated(): (run: Hook) => void {
    return (f) => { this.created.push(f); };
  }
  get onUpdated(): (run: Hook) => void {
    return (f) => { this.updated.push(f); };
  }
  get onMounted(): (run: Hook) => void {
    const { own } = this;
    return (f) => {
      const run = later(own, f), unseen = own.within;
      if (unseen === null) queueMicrotask(run);
      else unseen.mounted(run);
    };
  }
  get onUnmounted(): (run: () => void) => void {
    return (f) => this.own.onEnd(() => unread(f));
  }
  /** The element the page was started in. */
  get root(): HTMLElement {
    return this.own.app.root!;
  }
  /** For a package such as a router. */
  get out(): { begins(): (child: unknown) => any } {
    // (Asked for in vain it does no harm.)
    return { begins: () => (child) => {
      if (begun.begin === null) throw new Error('begins: import "velvet/web/begun" where the page starts');
      return begun.begin(this.own, child);
    } };
  }
}

/** `f` at some later time: for its component, if that is still there; an error goes to the scope around it. */
export const later = (own: Owner, f: Hook): (() => void) => guarded(own, () => { if (own.active) unread(() => owned(own, f)); }, false);

/** Gives every context these names: each function makes what stands under its name there. */
export function uses(names: Record<string, (cx: Context) => unknown>): void {
  for (const name in names) Object.defineProperty(Context.prototype, name, { configurable: true, get(this: Context) { return names[name](this); } });
}
