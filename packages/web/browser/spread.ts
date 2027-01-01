// A spread on an element: several attributes at once, of which each render may have others; its handlers and its `model`. Only a page with one in its JSX has
// this in its script. A `style` in it that is an object is done by style.ts, which a spread reaches through `more.style` (place.ts): it is there when some
// script of the page writes the word `style` (styled.ts), so a page whose spreads hold none has nothing of it.

import { Handler } from "./handler";
import { bindModel } from "./model";
import { LINKS, more, setAttr } from "./place";
import type { Model } from "./props";

declare const __DEV__: boolean;

type Fields = Record<string, unknown>;

/** The names out of a spread, where there may be any, that can't stand in a tag, or whose text a browser would run. (As the server's.) */
const UNSAFE = /^on|^srcdoc$|^$|[\s"'<>/=\u0000-\u001f]/i;

/** The handlers of an element with a spread, by their names. Each stays for good and does what the last render gave it. */
const handlers = new WeakMap<HTMLElement, Record<string, Handler>>();

function setHandlers(el: HTMLElement, now: Fields): void {
  const all = handlers.get(el) ?? {};
  for (const key in now) if (ON.test(key) && !all[key]) {
    handlers.set(el, all);
    el.addEventListener(key.slice(2).toLowerCase(), (all[key] = new Handler(null)));
  }
  for (const key in all) all[key].f = typeof now[key] === "function" ? (now[key] as Handler["f"]) : null;
}
const ON = /^on[A-Z]/;

/** The inputs whose `model` came out of a spread. `type`: what the input was then. */
const bounds = new WeakMap<HTMLElement, { bound: ReturnType<typeof bindModel>; type: string }>();

function setModel(el: HTMLInputElement, model: unknown, found: boolean): void {
  const is = Object(model) === model, { type } = el, was = bounds.get(el);
  if (was !== undefined) {
    if (is && was.type === type) return was.bound.give(model as Model);
    was.bound.end();
    bounds.delete(el);
  }
  if (is) bounds.set(el, { bound: bindModel(el, model as Model, found), type });
}

const STYLE = "style: a spread holds a style as an object, and no script of this page writes the word `style`: it is left out. Write style={…} on the tag, or the name where the object is made";

type Made = { into(el: HTMLElement, now: unknown, found: boolean): void };
const into = (v: unknown): boolean => typeof (v as Made | null)?.into === "function";

/** `value`, `was`: an object each, as transform.mjs writes it; `was` is none at first. `found`: a server wrote all of it, and only handlers and a `model` are still to be bound. */
export function setAll(el: HTMLElement, value: unknown, was: unknown = {}, found = false): void {
  const now = value as Fields, old = was as Fields;
  if (__DEV__ && now.ref != null) throw new Error("ref: write it on the tag itself, ref={…}: one out of a spread isn't taken");
  if (!found) for (const key in { ...old, ...now }) {
    const value = now[key], small = key.toLowerCase();
    if (value !== old[key] && !UNSAFE.test(key)) {
      if (key === "style" && more.style) more.style(el, value, old[key]);
      // A style as an object, and nothing in the page's script that makes one of it: no script of the page writes the word. (A text is an attribute as any.)
      else if (key !== "style" || typeof value !== "object" || value === null) setAttr(el, LINKS.has(small) ? small : key, value);
      else if (__DEV__) console.warn(STYLE);
    }
  }
  // (What a server wrote stays as it is, a style too that the page has no code for; a development build says that no later change of it will show.)
  else if (__DEV__ && !more.style && typeof now.style === "object" && now.style !== null) console.warn(STYLE);
  // An `html` out of a spread: only what `trustedHtml` made is one, and that brings what writes it (trusted.ts); a text is an attribute as any, above.
  const made = [now.html, old.html].find(into);
  (made as Made | undefined)?.into(el, now.html, found);
  if (__DEV__ && !made && typeof now.html === "object" && now.html !== null) throw new Error("html: only what trustedHtml(…) made is written as HTML, and this is another object");
  setHandlers(el, now);
  // (After the others: what an input is, its `type` says.)
  setModel(el as HTMLInputElement, now.model, found);
}
