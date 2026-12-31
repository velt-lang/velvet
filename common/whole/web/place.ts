// What a page does with one element: its attributes, and an input's two ways to a value.

import { effect, owned, owner } from "./owner";
import { unread, type Place } from "./signal";

/** Two ways between an input and `model.value`. `found`: the server wrote it, and it may have been used before the script was there. */
export function bindModel(el: HTMLInputElement, model: Place, found: boolean): void {
  // A checkbox holds true or false, or is one text of a list; a radio button is one text of several.
  const box = el.type === "checkbox", one = el.type === "radio", by = owner;
  const shown = (): unknown => {
    const now = model.value;
    return one ? now === el.value : box ? (Array.isArray(now) ? now.includes(el.value) : now === true) : String(now);
  };
  const is = (): unknown => (box || one ? el.checked : el.value);
  const take = (): void => {
    const now = unread(() => model.value);
    if (one) {
      if (el.checked) model.value = el.value;
    } else if (box) model.value = !Array.isArray(now) ? el.checked : el.checked ? [...now, el.value] : now.filter((v: string) => v !== el.value);
    else if (typeof now !== "number") model.value = el.value;
    else if (el.value.trim() !== "" && !Number.isNaN(Number(el.value))) model.value = Number(el.value);
  };
  const show = (): void => effect(() => {
    const now = shown();
    // While somebody types "1." into a number, the number is 1: what they typed stays.
    if (typeof unread(() => model.value) === "number" && Number(el.value) === Number(now) && el.value !== "") return;
    if (now !== is()) {
      if (box || one) el.checked = now as boolean;
      else el.value = now as string;
    }
  });
  // All that was typed and ticked is taken before any is shown: showing one radio button unticks another.
  if (found) queueMicrotask(() => { if (unread(shown) !== is()) take(); queueMicrotask(() => owned(by, show)); });
  else show();
  el.addEventListener(box || one || el.localName === "select" ? "change" : "input", take);
}

/** Links that would run a script instead of leading somewhere. */
const SCRIPT = /^[\u0000-\u0020]*j\s*a\s*v\s*a\s*s\s*c\s*r\s*i\s*p\s*t\s*:/i;
const LINKS = new Set(["href", "src", "action", "formaction", "xlink:href"]);
const NAME = /^[^\s"'<>/=\u0000-\u001f]+$/;

export function setAttr(el: HTMLElement, name: string, value: unknown): void {
  if (name === "...") {
    for (const [n, v] of Object.entries(value as object)) setAttr(el, n, v);
    return;
  }
  if (!NAME.test(name)) return;
  if (value == null || value === false || (LINKS.has(name) && SCRIPT.test(String(value)))) el.removeAttribute(name);
  else if (typeof value === "object") Object.assign(el.style, value);
  else el.setAttribute(name, value === true ? "" : String(value));
}
