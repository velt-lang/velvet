// Where errors go: the nearest error scope that is in the page.

import type { Owner } from "./owner";

const scopes = new WeakMap<Owner, (e: unknown) => void>();
export const onError = (own: Owner, tell: (e: unknown) => void): void => { scopes.set(own, tell); };

/** Tells the nearest scope around `by`; false: there is none. */
export function told(by: Owner, e: unknown): boolean {
  for (let o: Owner | null = by; o !== null; o = o.outer) {
    const tell = scopes.get(o);
    if (tell !== undefined) {
      tell(e);
      return true;
    }
  }
  return false;
}

/** `run`, whose errors go to the nearest scope. `placed`: the first time the error goes up to who places it. */
export function guarded(by: Owner, run: () => void, placed = true): () => void {
  let first = placed;
  return () => {
    if (first) {
      first = false;
      return run();
    }
    try {
      run();
    } catch (e) {
      if (!told(by, e)) throw e;
    }
  };
}
