// `Portal`: content whose place in the page is elsewhere. It lives and ends with the place where it is written, and its errors go to the scope around that.
// Only a page that names it has this in its script.

import { owned, owner } from "./owner";
import { Child, Part, removeNodes, type N } from "./part";
import { part, patched } from "./place-part";
import { Cursor } from "./cursor";
import { told } from "./scopes";

declare const __DEV__: boolean;

class PortalPart extends Part {
  /** Null until its place is found, and after it ended. */
  private inner: Part | null = null;
  private node: N;
  private by = owner;
  /** `at`: the place where it is written, which gets an empty text. A server wrote nothing there. */
  constructor(private v: Child, at: Cursor) {
    super();
    this.key = v.key;
    this.node = at.put(new Text());
    // A place that the same render brings is in the page when the render is done.
    if (!this.place(false)) queueMicrotask(() => {
      try {
        if (this.by.active && this.node.isConnected) owned(this.by, () => this.place(true));
      } catch (e) {
        if (!told(this.by, e)) reportError(e);
      }
    });
  }
  /** Puts the content at the end of its place; false: there is no such place in the page. `must`: then it goes to the body's end. */
  private place(must: boolean): boolean {
    const { to } = this.v.props, found = to === undefined ? document.body : document.querySelector(to as string);
    if (found === null) {
      if (!must) return false;
      if (__DEV__) throw new Error(`Portal: nothing in the page is "${to}"`);
    }
    this.inner = part(this.v.props.children, new Cursor(found ?? document.body, null, false));
    return true;
  }
  get first(): N {
    return this.node;
  }
  get last(): N {
    return this.node;
  }
  patch(v: unknown): boolean {
    if (!(v instanceof Child) || v.c !== this.v.c || v.key !== this.key || v.props.to !== this.v.props.to) return false;
    this.v = v;
    if (this.inner !== null) this.inner = patched(this.inner, v.props.children);
    return true;
  }
  end(): void {
    const { inner } = this;
    this.inner = null;
    if (inner === null) return;
    inner.end();
    removeNodes(inner);
  }
}

/** `<Portal to="#layer">…</Portal>`: what is between the tags stands at the end of the element that `to` finds, a selector; without one, of the body. */
export const Portal = { part: PortalPart } as unknown as (props: { to?: string; children?: unknown }) => { readonly __part: true };
