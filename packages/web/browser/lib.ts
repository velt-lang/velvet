// velvet/web: the page's half, what apps import in a browser. (Its types are index.d.ts, which tsc reads in its place.)

import { arrived, owned, Owner, page } from "./owner";
import { build, unread } from "./signal";
import { child, removeNodes } from "./part";
import { part } from "./place-part";
import { Cursor } from "./renderer";
import { page as renderer } from "./nodes";
import { Context, forgetDefaults, type Injectable } from "./cx";
import { late } from "./data";

export { ownPath } from "./own-path";
export type { Begun } from "./begun";
export { Signal, Computed } from "./signal";

/** `setup` runs once for each place the component stands in; the function it gives runs again when something it read changes. */
export function component(setup: (cx: any) => () => unknown): any {
  return Object.assign(() => null, { setup });
}
export const defineInjectable = <T>(name: string, make?: (cx: Context) => T): Injectable<T> => ({
  name,
  make: make ?? (() => { throw new Error(`inject: nothing around this component provides "${name}"`); }),
});
export const untrack = unread;
export const ref = (): { value: any } => ({ value: null });

/** Shows `app` in `root`, or makes alive what a server wrote there. What it gives ends it. */
export function start(app: any, root: HTMLElement, props: Record<string, unknown> = {}): () => void {
  const found = root.firstChild !== null, own = new Owner(null);
  const put = page.late;
  if (put !== undefined) page.late = (id) => {
    const key = String(id), then = late.get(key);
    late.delete(key);
    if (then === null) document.getElementById(`ui${id}`)?.remove();
    else put(id);
    // An error scope makes what is in it anew, which takes the values that came.
    if (key.startsWith("e")) then?.();
    arrived();
    if (!key.startsWith("e")) then?.();
  };
  page.taking = found;
  const all = build(() => owned(own, () => part(child(app, props), new Cursor(renderer, root, root.firstChild, found))));
  page.taking = false;
  return () => {
    all.end();
    own.end();
    removeNodes(all, renderer);
    forgetDefaults();
  };
}
