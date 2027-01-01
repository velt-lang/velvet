// A style and a spread on an element: several properties or attributes at once, of which each render may have others. Only a page with one in its JSX has
// this in its script, as with model.ts.

import { isProperty, isWhole } from "velvet/web/html/style";
import { Handler } from "./handler";
import { bindModel } from "./model";
import { owned, Owner, owner } from "./owner";
import { LINKS, setAttr } from "./place";
import type { Bound, Model } from "./props";

declare const __DEV__: boolean;

type Fields = Record<string, unknown>;
const fields = (v: unknown): Fields => (typeof v === "object" && v !== null ? (v as Fields) : {});

/** A style: an object, or a text as any attribute has. What only `was` had goes; what somebody else gave the element stays. */
export function setStyle(el: HTMLElement, value: unknown, was?: unknown): void {
  if (typeof value !== "object" || value === null) return setAttr(el, "style", value);
  if (typeof was === "string") el.removeAttribute("style");
  const now = fields(value), old = fields(was), { style } = el;
  const names = Object.keys({ ...old, ...now });
  if (names.every((name) => now[name] === old[name])) return;
  // All of them anew, in their order: `padding` takes `paddingLeft` with it, also when that is the same as before.
  for (const name of Object.keys(old)) style.removeProperty(cssName(name));
  for (const name in now) {
    const text = String(now[name] ?? ""), plain = text.replace(/\s*!\s*important\s*$/i, "");
    if (isProperty(name) && isWhole(text)) style.setProperty(cssName(name), plain, plain === text ? "" : "important");
  }
}

/** (`--gapX` is another one than `--gap-x`.) */
const cssName = (name: string): string => (name.startsWith("--") ? name : name.replace(/[A-Z]/g, (c) => `-${c.toLowerCase()}`));

/** The name to set for one out of a spread, where it may be anything: "" for one that can't stand in a tag, or whose text a browser would run. (As the server's.) */
function safe(name: string): string {
  const small = name.toLowerCase();
  return !/^[^\s"'<>/=\u0000-\u001f]+$/.test(name) || small.startsWith("on") || small === "srcdoc" ? "" : LINKS.has(small) ? small : name;
}

/** The handlers of an element with a spread, by their names. Each stays for good and does what the last render gave it. */
const handlers = new WeakMap<HTMLElement, Record<string, Handler>>();

function setHandlers(el: HTMLElement, now: Fields): void {
  const all = handlers.get(el) ?? {};
  for (const key in now) if (ON.test(key) && !Object.hasOwn(all, key)) {
    handlers.set(el, all);
    el.addEventListener(key.slice(2).toLowerCase(), (all[key] = new Handler(null)));
  }
  for (const key in all) all[key].f = typeof now[key] === "function" ? (now[key] as Handler["f"]) : null;
}
const ON = /^on[A-Z]/;

/** The inputs whose `model` came out of a spread. `type`: what the input was then. `own` ends the two ways between them. */
const bounds = new WeakMap<HTMLElement, { bound: Bound; type: string; own: Owner }>();

function setModel(el: HTMLInputElement, model: unknown, found: boolean): void {
  const is = model !== null && (typeof model === "object" || typeof model === "function"), { type } = el, was = bounds.get(el);
  if (was !== undefined) {
    if (is && was.type === type) return was.bound.give(model as Model);
    was.own.end();
    bounds.delete(el);
  }
  if (!is) return;
  const own = new Owner(owner);
  bounds.set(el, { bound: owned(own, () => bindModel(el, model as Model, found)), type, own });
}

type Made = { into(el: HTMLElement, now: unknown, found: boolean): void };
const into = (v: unknown): boolean => typeof v === "object" && v !== null && typeof (v as Made).into === "function";

/** `found`: a server wrote all of it, and only handlers and a `model` are still to be bound. */
export function setAll(el: HTMLElement, value: unknown, was?: unknown, found = false): void {
  const now = fields(value), old = fields(was);
  if (__DEV__ && now.ref != null) throw new Error("ref: write it on the tag itself, ref={…}: one out of a spread isn't taken");
  if (!found) for (const key in { ...old, ...now }) {
    const name = safe(key);
    if (now[key] !== old[key] && name !== "") (name === "style" ? setStyle(el, now[key], old[key]) : setAttr(el, name, now[key]));
  }
  // An `html` out of a spread: only what `trustedHtml` made is one, and that brings what writes it (trusted.ts); a text is an attribute as any, above.
  const made = into(now.html) ? now.html : old.html;
  if (into(made)) (made as Made).into(el, now.html, found);
  else if (__DEV__ && typeof now.html === "object" && now.html !== null) throw new Error("html: only what trustedHtml(…) made is written as HTML, and this is another object");
  setHandlers(el, now);
  // (After the others: what an input is, its `type` says.)
  setModel(el as HTMLInputElement, now.model, found);
}
