// What a component's setup is given in a page.

import { Computed, Effect, Signal, unread } from "./signal";
import { guarded } from "./scopes";
import { owned, Owner } from "./owner";
import { Loaded, Data } from "./data";
import { state } from "./state";
import type { Element } from "./jsx-runtime";

export interface Injectable<T> { name: string; make: (cx: any) => T }

/** The values that no component provides, one of each for the page. */
const defaults = new Map<unknown, unknown>();
/** What begun.ts puts here when a page imports it, so that no other page has its code. */
export const begun: { begin: ((own: Owner, child: unknown) => unknown) | null } = { begin: null };
/** The stores that are being made now. */
const making: string[] = [];

export class Context {
  /** What `errorScope` was told, for `component`. */
  scope: { fallback?: (e: Error, retry: () => void) => Element } | null = null;
  created: (() => void)[] = [];
  updated: (() => void)[] = [];
  late: Loaded<any>[] = [];
  readonly slots: any;

  constructor(readonly props: any, readonly own: Owner) {
    this.slots = new Proxy({}, {
      get(_, name) {
        const named = props.slots?.[name];
        if (named !== undefined) return named;
        return name === "default" && props.children !== undefined ? () => props.children : undefined;
      },
    });
  }

  signal = <T>(value: T): any => (typeof value === "object" && value !== null && (Object.getPrototypeOf(value) === Object.prototype) ? state(value) : new Signal(value));
  computed = <T>(make: () => T): Computed<T> => new Computed(make);
  effect = (run: (onCleanup: (f: () => void) => void) => void): void => {
    let ends: (() => void)[] = [];
    const clean = () => { const now = ends; ends = []; for (const f of now) unread(f); };
    const { own } = this;
    const go = guarded(own, () => { clean(); owned(own, () => run((f) => ends.push(f))); });
    const e = new Effect(go, own.depth);
    own.onEffectEnd(() => { e.end(); clean(); });
  };
  watch = <T>(source: () => T, call: (now: T, old: T | undefined) => void): void => {
    let old: T | undefined, first = true;
    this.effect(() => {
      const now = source();
      if (!first && !Object.is(now, old)) unread(() => call(now, old));
      old = now;
      first = false;
    });
  };
  onCreated = (f: () => void): void => { this.created.push(f); };
  onUpdated = (f: () => void): void => { this.updated.push(f); };
  onMounted = (f: () => void): void => {
    const { own } = this, run = guarded(own, () => { if (own.active) unread(() => owned(own, f)); }, false), unseen = own.within;
    if (unseen === null) queueMicrotask(run);
    else unseen.mounted(run);
  };
  /** For a package such as a router. */
  get out() {
    // (Asked for in vain it does no harm.)
    return { begins: () => (child: unknown) => {
      if (begun.begin === null) throw new Error('begins: import "velvet/web/begun" where the page starts');
      return begun.begin(this.own, child);
    } };
  }
  onUnmounted = (f: () => void): void => { this.own.onEnd(() => unread(f)); };
  expose = (api: unknown): void => {
    const { ref } = this.props;
    if (ref === undefined) return;
    ref.value = api;
    this.own.onEnd(() => { if (ref.value === api) ref.value = null; });
  };
  provide = <T>(what: Injectable<T>, value?: T): T => {
    const it = value === undefined ? unread(() => what.make(this)) : value;
    (this.own.provided ??= new Map()).set(what, it);
    return it;
  };
  inject = <T>(what: Injectable<T>): T => {
    for (let o: Owner | null = this.own; o !== null; o = o.outer) if (o.provided?.has(what)) return o.provided.get(what) as T;
    if (!defaults.has(what)) {
      // It is the whole app's: owned by it, and it sees what is provided there alone.
      let app = this.own;
      while (app.outer !== null) app = app.outer;
      if (making.includes(what.name)) throw new Error(`inject: stores that need each other: ${[...making, what.name].join(" → ")}`);
      making.push(what.name);
      try {
        defaults.set(what, unread(() => what.make(new Context({}, app))));
      } finally {
        making.pop();
      }
    }
    return defaults.get(what) as T;
  };
  errorScope = (options: { fallback?: (e: Error, retry: () => void) => Element }): void => { this.scope = options; };
  useData = <T>(key: () => string | null, load: () => Promise<T>, options: { late?: boolean } = {}): Data<T> => {
    const unseen = this.own.within;
    const data = new Data<T>(key, load, () => unseen?.look());
    if (!options.late) unseen?.load(() => data.there);
    if (data.first !== null) this.late.push(data.first);
    this.effect(() => data.follow());
    return data;
  };
}

/** An app that ends leaves none of them for the next. */
export const forgetDefaults = (): void => defaults.clear();
