// Content whose place in the page is elsewhere.

import { Child, Part, removeNodes, type N } from "./part";
import { part, patched } from "./place-part";
import type { Cursor } from "./cursor";

export class ElsewherePart extends Part {
  private inner: Part;
  private node: N;
  /** `to`: where the children go; at the place itself is an empty text. */
  constructor(private v: Child, at: Cursor, to: Cursor) {
    super();
    this.key = v.key;
    this.node = at.put(new Text());
    this.inner = part(v.props.children, to);
  }
  get first(): N {
    return this.node;
  }
  get last(): N {
    return this.node;
  }
  patch(v: unknown): boolean {
    if (!(v instanceof Child) || v.c !== this.v.c || v.key !== this.key) return false;
    this.inner = patched(this.inner, v.props.children);
    return true;
  }
  end(): void {
    this.inner.end();
    removeNodes(this.inner);
  }
}
