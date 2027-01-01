// A style and a spread on an element: several properties or attributes at once, of which each render may have others. Only a page with one in its JSX has
// this in its script, as with model.ts.

import { isProperty, isWhole } from "velvet/web/html/style";
import { LINKS, setAttr } from "./place";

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

export function setAll(el: HTMLElement, value: unknown, was?: unknown): void {
  const now = fields(value), old = fields(was);
  for (const key in { ...old, ...now }) {
    const name = safe(key);
    if (now[key] !== old[key] && name !== "") (name === "style" ? setStyle(el, now[key], old[key]) : setAttr(el, name, now[key]));
  }
}
