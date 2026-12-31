// The props that a component sees, and the models among them.

import { placeOf, readerNow, track, type Effect, type Place, type Readers } from "./signal";

/** `model={() => state.name}`, or one that is passed on, as something with a value. */
export class Bound implements Place {
  constructor(private of: Place | (() => unknown)) {}
  get value(): any {
    return typeof this.of === "function" ? this.of() : this.of.value;
  }
  set value(v: any) {
    const place = typeof this.of === "function" ? placeOf(this.of) : this.of;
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

/** The props with their `model`s as something with a value: the same one as long as the component is there. */
export function bound(c: any, given: Record<string, unknown>, old?: Record<string, unknown>): Record<string, unknown> {
  let out = given;
  for (const name in given) {
    if (name !== "model" && !name.startsWith("model:")) continue;
    if (out === given) out = { ...given };
    const to = name === "model" ? name : name.slice(6), was = old?.[to], v = given[name];
    if (to !== name) delete out[name];
    // A function that is written anew in each render reads the same place, or another: asked each time.
    if (was instanceof Bound) {
      (was as any).of = v;
      out[to] = was;
    } else out[to] = new Bound(v as any);
  }
  return out;
}
