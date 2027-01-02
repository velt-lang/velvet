// router (internal): `Chain`, things one after the other that never change after they are made: what a route and a table hold, which all requests read.

export class Chain<T> {
  readonly it: T;
  readonly next: Chain<T> | null;

  constructor(it: T, next: Chain<T> | null) {
    this.it = it;
    this.next = next;
  }
}

/** In their order; null: there is none. */
export function chained<T>(all: readonly T[]): Chain<T> | null {
  let first: Chain<T> | null = null;
  for (let i: number = all.length - 1; i >= 0; i--) {
    first = new Chain<T>(all[i], first);
  }
  return first;
}
