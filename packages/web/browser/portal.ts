// `Portal`: content whose place in the page is elsewhere. It lives and ends with the place where it is written, and its errors go to the scope around that.
// Only a page that names it has this in its script.

import { owned, owner } from "velvet/reactive/page/owner";
import { Child, Part, type N } from "velvet/core/page/part";
import { removeNodes } from "./text";
import { part, patched } from "./place-part";
import { Cursor } from "./cursor";
import { told } from "velvet/reactive/page/scopes";

declare const __DEV__: boolean;

class PortalPart extends Part {
  /** Null until its place is found, and after it ended. */
  private inner: Part | null = null;
  private node: N;
  private by = owner;
  private ended = false;
  /** `at`: the place where it is written, which gets an empty text. A server wrote nothing there. */
  constructor(private v: Child, at: Cursor) {
    super();
    this.key = v.key;
    this.node = at.put(new Text());
    const unseen = this.by.within;
    // What is made before it is shown (a router's next page) has its content when it is shown, and never when it is given up.
    if (unseen !== null) unseen.mounted(() => this.later());
    // A place that the same render brings is in the page when the render is done.
    else if (!this.place(false)) queueMicrotask(() => this.later());
  }
  private later(): void {
    try {
      if (!this.ended) owned(this.by, () => this.place(true));
    } catch (e) {
      if (!told(this.by, e)) reportError(e);
    }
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
    this.ended = true;
    if (inner === null) return;
    inner.end();
    removeNodes(inner);
  }
}

/**
 * `<Portal to="#layer">…</Portal>`: what is between the tags stands at the end of the element that `to` finds, a selector; without one, of the body.
 * The place is looked for once and has to outlive what is put there. Two for one place stand in the order in which they were made.
 */
export const Portal = { part: PortalPart } as unknown as (props: { to?: string; children?: unknown }) => { readonly __part: true };
