// velvet/web: the page's half, what apps import in a browser. (Its types are index.d.ts, which tsc reads in its place.)

import type { Context } from "./cx";
import { owned, Owner, owner, takeover } from "./owner";
import { child, target, type Part } from "./part";
import { removeNodes } from "./text";
import { part, patched } from "./place-part";
import { Cursor } from "./cursor";
import { ErrorPart } from "./errors";
import { gone } from "./late";
import { Scoped } from "./scope";
import { onSeen } from "./sleep";
import { page } from "./sent";
import { build, unread } from "./signal";

export type { Begun } from "./begins";
export { refreshLoads } from "./refresh";
export { ownPath } from "./own-path";
export { Portal } from "./portal";
export { focusWrong } from "./wrong";
export { Ref, ref } from "./ref";
export { replace } from "./replace";
export { Computed, Signal } from "./signal";
export { defineInjectable, Injectable } from "./stores";
export { debounce, numberOrNull, numeric, trimmed, view, whenLeft } from "./view";

// What the files that know no element take from a page (part.ts).
Object.assign(target, {
  shown: (was: Part | null, v: unknown, at: Cursor) => (was === null ? part(v, at) : patched(was, v)),
  seen: onSeen,
  loading: () => document.readyState === "loading",
  gone,
  atEnd: (run: () => void) => document.addEventListener("DOMContentLoaded", run),
});
Scoped.part = ErrorPart;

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
  const at = new Cursor(root, root.firstChild, found), show = () => build(() => owned(own, () => part(child(app, props), at)));
  const all = takeover(found, show);
  // The page is alive: what it held back is shown by the app.
  if (found) delete page.kept;
  // (What follows an app in the page's own body may be anybody's.)
  if (root !== document.body) at.rest(null);
  return () => {
    all.end();
    own.end();
    removeNodes(all);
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
