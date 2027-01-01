// Stores and provided values: `inject` and `provide` of a context.

import { Context } from "./cx";
import { unread } from "./signal";

/** Names something that components find through those around them. `make`: the value when none around provides one, made once for the app. */
export class Injectable<T> {
  constructor(readonly name: string, readonly make: ((cx: Context) => T) | null) {}
}
export const defineInjectable = <T>(name: string, make?: (cx: Context) => T): Injectable<T> => new Injectable(name, make ?? null);

declare module "./cx" {
  interface Context {
    readonly inject: <T>(what: Injectable<T>) => T;
    readonly provide: <T>(what: Injectable<T>, value: T) => void;
  }
}

/** The stores that are being made now. */
const making: string[] = [];

export const provide = ({ own }: Context) => <T>(what: Injectable<T>, value: T): void => { (own.provided ??= new Map()).set(what, value); };

export const inject = ({ own }: Context) => <T>(what: Injectable<T>): T => {
  for (let o: typeof own | null = own; o !== null; o = o.outer) if (o.provided?.has(what)) return o.provided.get(what) as T;
  const { name, make } = what, { app } = own;
  if (make === null) throw new Error(`inject: nothing around this component provides "${name}"`);
  if (making.includes(name)) throw new Error(`inject: stores that need each other: ${[...making, name].join(" → ")}`);
  making.push(name);
  try {
    // It is the whole app's: owned by it, it ends with it, and it sees what is provided there alone.
    const cx = new Context({}, app), it = unread(() => make(cx));
    provide(cx)(what, it);
    return it;
  } finally {
    making.pop();
  }
};
