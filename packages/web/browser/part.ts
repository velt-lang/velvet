// What is shown: a part has at least one node, and takes over what the next render gives in its place.

import type { Row } from "./order";
import type { Cursor, Renderer } from "./renderer";
import { late } from "./sent";

export type N = any;
export type R = Renderer<N>;
export type Key = string | number | undefined;

/** Something that is shown: it has at least one node. */
export abstract class Part implements Row<N> {
  key: Key = undefined;
  abstract get first(): N;
  abstract get last(): N;
  /** Takes over `v` if it is the same kind of thing; false: put another in its place. */
  abstract patch(v: unknown, r: R): boolean;
  /** Ends what is alive in it; its nodes are the caller's. */
  abstract end(): void;
}

export const isText = (v: unknown): boolean => typeof v === "string" || typeof v === "number";

export const textOf = (v: unknown): string => (isText(v) ? String(v) : "");

export class TextPart extends Part {
  constructor(readonly node: N, private now: unknown) {
    super();
  }
  get first(): N {
    return this.node;
  }
  get last(): N {
    return this.node;
  }
  patch(v: unknown, r: R): boolean {
    if (typeof v === "object" && v !== null) return false;
    if (v !== this.now) {
      r.text(this.node, textOf(v));
      this.now = v;
    }
    return true;
  }
  end(): void {}
}

export const edge = (p: Part | N, first: boolean): N => (p instanceof Part ? (first ? p.first : p.last) : p);

/** Something shown that puts itself into its place. */
export abstract class Self {
  abstract place(at: Cursor): Part;
}

/** What JSX of a component gives. */
export class Child {
  constructor(readonly c: (props: any) => any, readonly props: Record<string, unknown>, readonly key: Key) {}
}

export const child = (c: any, props: Record<string, unknown>, key?: Key): Child => new Child(c, props, key);

/** A component of the library with a part of its own. */
export function builtIn(part: new (v: Child, at: Cursor) => Part, more: object = {}): (props: any) => unknown {
  return Object.assign(() => null, { part }, more);
}

/** Late content that comes for a place that is gone is for nobody. */
export function gone(mark: string | null): void {
  if (mark !== null && late.has(mark)) late.set(mark, null);
}

export function removeNodes(p: Part, r: R): void {
  const { last } = p, parent = r.parent(last);
  for (let n = p.first; ; ) {
    const next = r.next(n);
    r.remove(parent, n);
    if (n === last) return;
    n = next;
  }
}
