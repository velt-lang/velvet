// What a component's setup is given in a page.

import { Computed, Effect, Signal, unread } from "./signal";
import { guarded } from "./scopes";
import { owned, Owner } from "./owner";
import { AsyncState, type Keyed } from "./data";
import type { Ref } from "./ref";
import { state } from "./state";

/** Names something that components find through those around them. `make`: the value when none around provides one, made once for the app. */
export class Injectable<T> {
  constructor(readonly name: string, readonly make: ((cx: Context) => T) | null) {}
}
export const defineInjectable = <T>(name: string, make?: (cx: Context) => T): Injectable<T> => new Injectable(name, make ?? null);
export interface ErrorScope {
  fallback?: (error: Error, retry: () => void) => unknown;
  onError?: (error: Error) => void;
}
type Hook = () => unknown;

/** The values that no component provides, one of each for the page. */
const defaults = new Map<unknown, unknown>();
/** What begun.ts puts here when a page imports it, so that no other page has its code. */
export const begun: { begin: ((own: Owner, child: unknown) => any) | null } = { begin: null };
/** The stores that are being made now. */
const making: string[] = [];

export class Context {
  /** What `errorScope` was told, for `component`. */
  scope: ErrorScope | null = null;
  created: Hook[] = [];
  updated: Hook[] = [];
  late: AsyncState<any>[] = [];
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
  watch = <T>(source: () => T, call: (now: T, before: T) => void): void => {
    let old: T, first = true;
    this.effect(() => {
      const now = source();
      if (!first && !Object.is(now, old)) unread(() => call(now, old));
      old = now;
      first = false;
    });
  };
  onCreated = (f: Hook): void => { this.created.push(f); };
  onUpdated = (f: Hook): void => { this.updated.push(f); };
  onMounted = (f: Hook): void => {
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
  onSleep = (f: Hook): void => this.seen(true, f);
  onWake = (f: Hook): void => this.seen(false, f);
  /** A page that is left is hidden first, so one event says it all. */
  private seen(hidden: boolean, f: Hook): void {
    const { own } = this, run = guarded(own, () => { unread(() => owned(own, f)); }, false);
    const turn = () => { if (document.hidden === hidden) run(); };
    document.addEventListener("visibilitychange", turn);
    own.onEnd(() => document.removeEventListener("visibilitychange", turn));
  }
  /** The element the page was started in. */
  get root(): HTMLElement {
    return this.own.app.root!;
  }
  expose = (api: any): void => {
    const ref: Ref<any> | undefined = this.props.ref;
    if (ref === undefined) return;
    ref.current = api;
    this.own.onEnd(() => { if (ref.current === api) ref.current = null; });
  };
  provide = <T>(what: Injectable<T>, value: T): void => { (this.own.provided ??= new Map()).set(what, value); };
  inject = <T>(what: Injectable<T>): T => {
    for (let o: Owner | null = this.own; o !== null; o = o.outer) if (o.provided?.has(what)) return o.provided.get(what) as T;
    if (!defaults.has(what)) {
      // It is the whole app's: owned by it, and it sees what is provided there alone.
      const { app } = this.own, { make } = what;
      if (make === null) throw new Error(`inject: nothing around this component provides "${what.name}"`);
      if (making.includes(what.name)) throw new Error(`inject: stores that need each other: ${[...making, what.name].join(" → ")}`);
      making.push(what.name);
      try {
        defaults.set(what, unread(() => make(new Context({}, app))));
      } finally {
        making.pop();
      }
    }
    return defaults.get(what) as T;
  };
  errorScope = (options: ErrorScope): void => { this.scope = options; };
  useData = <T>(key: Keyed, load: (context: { signal: AbortSignal }) => Promise<T>, options: { late?: boolean } = {}): AsyncState<T> => {
    const unseen = this.own.within;
    const data = new AsyncState<T>(key, load, () => unseen?.look());
    if (!options.late) unseen?.load(() => data.there);
    if (data.state !== "idle") this.late.push(data);
    this.own.onEnd(() => {
      data.end();
      // (What is begun waits for it no longer: its component has failed, or went.)
      unseen?.look();
    });
    if (typeof key === "function") this.effect(() => data.follow());
    return data;
  };
}

/** An app that ends leaves none of them for the next. */
export const forgetDefaults = (): void => defaults.clear();
