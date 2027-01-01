// The props that a component sees, and the model among them.

import { Computed, noted, placeOf, readerNow, Signal, track, unread, type Effect, type Place, type Readers } from "./signal";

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
        if (who !== null && who !== this.$render) this.$readers = track(this.$readers);
        return this.$now[name];
      },
    });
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
