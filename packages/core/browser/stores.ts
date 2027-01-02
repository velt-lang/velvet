// Stores and provided values: `inject` and `provide` of a context.

import { Context } from "./cx";
import type { Owner } from "velvet/reactive/page/owner";
import { unread } from "velvet/reactive/page/signal";

/** Names something that components find through those around them. `make`: the value when none around provides one, made once for the app. */
export class Injectable<T> {
  constructor(readonly name: string, readonly make: ((cx: Context) => T) | null) {}
}
export const defineInjectable = <T>(name: string, make?: (cx: Context) => T): Injectable<T> => new Injectable(name, make ?? null);

/** The stores that are being made now. */
const making: string[] = [];

export const provide = (own: Owner) => <T>(what: Injectable<T>, value: T): void => { (own.provided ??= new Map()).set(what, value); };

export const inject = (own: Owner) => <T>(what: Injectable<T>): T => {
  for (let o: Owner | null = own; o !== null; o = o.outer) if (o.provided?.has(what)) return o.provided.get(what) as T;
  const { name, make } = what, { app } = own;
  if (make === null) throw new Error(`inject: nothing around this component provides "${name}"`);
  if (making.includes(name)) throw new Error(`inject: stores that need each other: ${[...making, name].join(" → ")}`);
  making.push(name);
  try {
    // It is the whole app's: owned by it, it ends with it, and it sees what is provided there alone.
    const it = unread(() => make(new Context({}, app)));
    provide(app)(what, it);
    return it;
  } finally {
    making.pop();
  }
};
