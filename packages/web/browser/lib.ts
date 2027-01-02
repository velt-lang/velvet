// velvet/web: the page's half, what apps import in a browser. (Its types are index.d.ts, which tsc reads in its place.)

import type { Context } from "velvet/core/page/cx";
import { owned, Owner, owner, takeover } from "velvet/reactive/page/owner";
import { child, target } from "velvet/core/page/part";
import { removeNodes } from "./text";
import { part, patched } from "./place-part";
import { Cursor } from "./cursor";
import { ErrorPart } from "./errors";
import { Scoped } from "velvet/core/page/scope";
import { onSeen } from "./sleep";
import { page } from "velvet/core/page/sent";
import { build, unread } from "velvet/reactive/page/signal";

export type { Begun } from "velvet/core/page/begins";
export { carried } from "./carried";
export { refreshLoads } from "velvet/core/page/refresh";
export { ownPath } from "velvet/core/page/own-path";
export { Portal } from "./portal";
export { focusWrong } from "./wrong";
export { Ref, ref } from "velvet/core/page/ref";
export { TrustedHtml, trustedHtml } from "./trusted";
export { replace } from "velvet/reactive/page/replace";
export { Computed, Signal } from "velvet/reactive/page/signal";
export { defineInjectable, Injectable } from "velvet/core/page/stores";
export { debounce, numberOrNull, numeric, trimmed, view, whenLeft } from "velvet/reactive/page/view";

// What the files that know no element take from a page (part.ts).
target.shown = patched;
target.seen = onSeen;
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
