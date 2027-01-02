// The props that a component sees, and the model among them.

import { Computed, inBuild, noted, placeOf, readerNow, Signal, track, unread, type Effect, type Place, type Readers } from "velvet/reactive/page/signal";

export type Model = Place | (() => unknown);
/** What `model` is given, `() => state.name` or a signal, as one place with a value: the same as long as its component or its input is there. */
export class Bound implements Place {
  readonly of: Signal<Model>;
  /** Worked out, so that who reads it hears only of another value: a function is written anew in each render, and mostly reads the same place. */
  private now = new Computed(() => {
    const of = this.of.value;
    return typeof of === "function" ? of() : of.value;
  });
  constructor(of: Model) {
    this.of = new Signal(of);
  }
  /** What the next render gives in its place. */
  give(of: Model): void {
    this.of.value = of;
  }
  get value(): any {
    const now: any = this.now.value;
    noted(() => this);
    return now;
  }
  peek(): unknown {
    return unread(() => this.now.value);
  }
  set value(v: any) {
    const of = this.of.peek(), place = typeof of === "function" ? placeOf(of) : of;
    if (place === null) throw new Error("model: its function reads nothing that can be written");
    place.value = v;
  }
}

/**
 * The props a component sees: one object for its whole life, whose fields are what the parent's
 * last render gave. The render function runs anyway when one changes; a `computed` or an effect
 * made in setup that reads one is told too.
 */
export class Props {
  $readers: Readers | null = null;
  constructor(public $now: Record<string, unknown>, public $render: Effect | null) {}
}

export type PropsClass = { new (now: Record<string, unknown>): Props; names: Set<string> };

export function propsClass(): PropsClass {
  return class extends Props {
    static names = new Set<string>();
    constructor(now: Record<string, unknown>) {
      super(now, null);
    }
  };
}

export function fieldsOf(c: PropsClass, props: Record<string, unknown>): void {
  for (const name in props) {
    if (c.names.has(name)) continue;
    c.names.add(name);
    Object.defineProperty(c.prototype, name, {
      get(this: Props) {
        const who = readerNow();
        if (__DEV__) reads(this, name, who !== null);
        if (who !== null && who !== this.$render) this.$readers = track(this.$readers);
        return this.$now[name];
      },
    });
  }
}

declare const __DEV__: boolean;

/** In a development build, the props that were read, by component: true once something that follows them has, false while only the setup has. */
const followed = __DEV__ ? new WeakMap<Props, Map<string, boolean>>() : null;
function reads(props: Props, name: string, follows: boolean): void {
  if (!follows && !inBuild()) return;
  const of = followed!.get(props) ?? new Map<string, boolean>();
  followed!.set(props, of);
  of.set(name, follows || of.get(name) === true);
}
/**
 * Whether two values of a prop may be the same one written twice: `keys={["a"]}` and what stands between tags are made anew at each render. Plain values are
 * compared, by themselves and as the fields of an object; of what lies deeper nothing is said.
 */
function alike(a: unknown, b: unknown, deep = false): boolean {
  if (typeof a === "function" && typeof b === "function") return true;
  if (typeof a !== "object" || typeof b !== "object" || a === null || b === null) return Object.is(a, b);
  const x = a as Record<string, unknown>, y = b as Record<string, unknown>;
  return deep || (Object.keys(x).length === Object.keys(y).length && Object.keys(x).every((name) => alike(x[name], y[name], true)));
}
/** What was said already, by component. */
const told = __DEV__ ? new WeakMap<PropsClass, Set<string>>() : null;
/** Says which prop has another value now that only the setup has read, once for each component. (A prop called `initial…` or `default…` says itself that its first value is meant.) */
export function missed(props: Props, c: PropsClass, old: Record<string, unknown>): void {
  for (const [name, follows] of followed!.get(props) ?? []) {
    if (follows || alike(old[name], props.$now[name]) || /^(initial|default)([A-Z]|$)/.test(name)) continue;
    const said = told!.get(c) ?? new Set<string>();
    told!.set(c, said);
    if (!said.has(name)) console.warn(`The prop \`${name}\` was read once, in the setup, and has another value now, which nothing shows. Read props.${name} in the render, or in computed(…) or an effect. If its first value is meant, call it \`initial${name[0].toUpperCase()}${name.slice(1)}\`.`);
    said.add(name);
  }
}

/** What `<Row {...props} />` passes on. */
export const spread = (v: any): object => (v instanceof Props ? v.$now : v);

/** The props with their `model` as something with a value: the same one as long as the component is there. */
export function bound(given: Record<string, unknown>, old?: Record<string, unknown>): Record<string, unknown> {
  const { model } = given as { model?: any }, was = old?.model;
  if (model === undefined) return given;
  if (was instanceof Bound) was.give(model);
  return { ...given, model: was instanceof Bound ? was : new Bound(model) };
}
