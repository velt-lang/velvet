// What is shown: a part has at least one node, and takes over what the next render gives in its place.

import type { Row } from "./order";
import type { Cursor } from "./cursor";

export type N = any;
export type Key = string | number | undefined;

/** Something that is shown: it has at least one node. */
export abstract class Part implements Row {
  key: Key = undefined;
  abstract get first(): N;
  abstract get last(): N;
  /** Takes over `v` if it is the same kind of thing; false: put another in its place. */
  abstract patch(v: unknown): boolean;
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
  patch(v: unknown): boolean {
    if (typeof v === "object" && v !== null) return false;
    if (v !== this.now) {
      this.node.data = textOf(v);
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

export function removeNodes(p: Part): void {
  const { last } = p, parent = last.parentNode;
  for (let n = p.first; ; ) {
    const next = n.nextSibling;
    n.remove();
    if (n === last) return;
    n = next;
  }
}
