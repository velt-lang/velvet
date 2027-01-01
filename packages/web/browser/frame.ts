// The page's signals under the names of velvet/reactive/frame, for the tests that both have to pass (common/page/signals.mjs).

import { Owner as Base } from "./owner";
import { Computed as Made, Effect, Signal as Followed, unread } from "./signal";
import { state } from "./state";

export { clock, flush } from "./signal";
export { replace } from "./replace";
export const untrack = unread;

let here: Owner | null = null;

/** What signals, effects and cleanups made now belong to. */
export class Owner {
  readonly base: Base;
  constructor(outer: Owner | null) {
    this.base = new Base(outer?.base ?? null);
  }
  get active(): boolean {
    return this.base.active;
  }
  within(run: () => void): void {
    const outer = here;
    here = this;
    try {
      run();
    } finally {
      here = outer;
    }
  }
  end(): void {
    this.base.end();
  }
}
export const owner = (): Owner => new Owner(here);
export const onCleanup = (run: () => void): void => here?.base.onEnd(run);

export function effect(run: () => void): void {
  const outer = here ?? new Owner(null);
  let own: Owner | null = null;
  const e = new Effect(() => {
    if (own !== null) unread(() => own!.end());
    own = new Owner(outer);
    own.within(run);
  }, outer.base.depth);
  outer.base.onEffectEnd(() => {
    e.end();
    own!.end();
  });
}

/** `followed` false: a plain field. */
export const Signal = function <T>(value: T, followed: boolean): { value: T } {
  return followed ? new Followed(value) : { value };
} as unknown as { new <T>(value: T, followed: boolean): { value: T } };
export const Computed = function <T>(make: () => T, followed: boolean): { readonly value: T } {
  return new Made(followed ? make : () => unread(make));
} as unknown as { new <T>(make: () => T, followed: boolean): { readonly value: T } };
export const followed = (it: any): any => state(it);
export function signal(value: any, follows: ((it: any) => any) | null): any {
  const plain = Object.getPrototypeOf(value) === Object.prototype;
  return !plain ? new Signal(value, follows !== null) : follows === null ? value : follows(value);
}
