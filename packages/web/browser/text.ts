// A text in the page, and what is asked of a part's nodes.

import { Part, type N } from "velvet/core/page/part";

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

export function removeNodes(p: Part): void {
  const { last } = p, parent = last.parentNode;
  for (let n = p.first; ; ) {
    const next = n.nextSibling;
    n.remove();
    if (n === last) return;
    n = next;
  }
}
