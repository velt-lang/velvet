// velvet/web: the page's half, what apps import in a browser. (Its types are index.d.ts, which tsc reads in its place.)

import { type Context, forgetDefaults } from "./cx";
import { page as renderer } from "./nodes";
import { owned, Owner, owner } from "./owner";
import { child, removeNodes } from "./part";
import { part } from "./place-part";
import { Cursor } from "./renderer";
import { listen, takeover } from "./sent";
import { build, unread } from "./signal";

export type { Begun } from "./begun";
export { defineInjectable, Injectable } from "./cx";
export { ownPath } from "./own-path";
export { Ref, ref } from "./ref";
export { Computed, Signal } from "./signal";
export { numberOrNull, numeric, trimmed, view } from "./view";

/** `setup` runs once for each place the component stands in; the function it gives runs again when something it read changes. */
export function component(setup: (cx: Context) => () => unknown): any {
  return Object.assign(() => null, { setup });
}
/** The same, whose context has `root` by its type too. */
export const webComponent = component;
export const untrack = unread;
/** `run` when what is made now ends: for a package such as a router, whose calls in a setup end with the component. */
export const onCleanup = (run: () => void): void => owner.onEnd(run);

/** Shows `app` in `root`, or makes alive what a server wrote there. What it gives ends it. */
export function start(app: any, root: HTMLElement, props: Record<string, unknown> = {}): () => void {
  const found = root.firstChild !== null, own = new Owner(null);
  own.root = root;
  listen();
  const show = () => build(() => owned(own, () => part(child(app, props), new Cursor(renderer, root, root.firstChild, found))));
  const all = found ? takeover(show) : show();
  return () => {
    all.end();
    own.end();
    removeNodes(all, renderer);
    forgetDefaults();
  };
}

/** Takes over the server's page in `root`. */
export function hydrate(app: any, root: HTMLElement): void {
  start(app, root);
}

/** Shows `app` in an empty `root`; what is returned ends it. */
export function mount(app: any, root: HTMLElement): () => void {
  if (root.firstElementChild !== null || root.textContent!.trim() !== "") throw new Error("mount: there is something in the element already; `hydrate` takes over what a server wrote");
  // (The line break between its tags in the page's source.)
  root.textContent = "";
  return start(app, root);
}
