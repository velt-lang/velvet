// What a component's setup is given in a page. Each name is a getter, so that a component costs only what it takes out.

import type { Begun } from "./begins";
import type { AsyncState, Keyed, Load, Loads } from "./data";
import { target, type N } from "./part";
import { owned, Owner } from "velvet/reactive/page/owner";
import { expose } from "./ref";
import { errorScope, type ErrorScope } from "./scope";
import { guarded } from "velvet/reactive/page/scopes";
import { Computed, Effect, Signal, unread } from "velvet/reactive/page/signal";
import { state } from "velvet/reactive/page/state";
import { inject, provide, type Injectable } from "./stores";
import { watch } from "./watch";

type Hook = () => unknown;
type Cleanups = (onCleanup: (end: () => void) => void) => void;

/** What begun.ts puts here when a page imports it, so that no other page has its code. */
export const begun: { begin: ((own: Owner, child: unknown) => Begun) | null } = { begin: null };
/** What data.ts puts here when a file of the app writes `useData`, so that a page without data has none of its code. */
export const loading: { of: (cx: Context) => Loads } = {
  of: () => {
    throw new Error("useData: write its name out, so that the page takes in what loads");
  },
};

const signal = (value: any): any => (typeof value === "object" && value !== null && Object.getPrototypeOf(value) === Object.prototype ? state(value) : new Signal(value));
const computed = <T>(make: () => T): Computed<T> => new Computed(make);

export class Context {
  /** What stands around what it shows: an error scope. */
  around: ((render: () => unknown) => () => unknown) | null = null;
  /** What it loads; for a component that loads nothing null. */
  loads: Loads | null = null;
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
  get onSleep(): (run: Hook) => void {
    return (f) => target.seen(this.own, true, f);
  }
  get onWake(): (run: Hook) => void {
    return (f) => target.seen(this.own, false, f);
  }
  get watch(): <T>(source: () => T, run: (now: T, before: T) => void) => void {
    return watch(this);
  }
  get provide(): <T>(what: Injectable<T>, value: T) => void {
    return provide(this.own);
  }
  get inject(): <T>(what: Injectable<T>) => T {
    return inject(this.own);
  }
  get errorScope(): (options: ErrorScope) => void {
    return errorScope(this);
  }
  get useData(): <T>(key: Keyed, load: Load<T>, options?: { late?: boolean }) => AsyncState<T> {
    return (key, load, options) => (this.loads ??= loading.of(this)).add(key, load, options?.late);
  }
  get expose(): (api: any) => void {
    return expose(this);
  }
  /** The element the page was started in. */
  get root(): N {
    return this.own.app.root!;
  }
  /** For a package such as a router. */
  get out(): { begins(): (child: unknown) => any } {
    // (Asked for in vain it does no harm.)
    return { begins: () => (child) => {
      if (begun.begin === null) throw new Error("begins: velvet/web/begun has to be imported where the page starts");
      return begun.begin(this.own, child);
    } };
  }
}

/** `f` at some later time: for its component, if that is still there; an error goes to the scope around it. */
export const later = (own: Owner, f: Hook): (() => void) => guarded(own, () => { if (own.active) unread(() => owned(own, f)); }, false);
