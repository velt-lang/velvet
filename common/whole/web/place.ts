// What a page does with one element: its attributes, and an input's two ways to a value.

import { effect, owned, owner } from "./owner";
import { unread, type Place } from "./signal";

/** What counts as a number: as velvet/core's `decimal`. */
const DECIMAL = /^[+-]?(\d+\.?\d*|\.\d+)(e[+-]?\d{1,2})?$/i;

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
    else if (DECIMAL.test(el.value.trim())) model.value = Number(el.value);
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
  // What is no number is forgotten when the field is left.
  el.addEventListener("blur", () => {
    const now = unread(() => model.value);
    if (!box && !one && typeof now === "number" && (el.value.trim() === "" || Number(el.value) !== now)) el.value = String(now);
  });
}

const LINKS = new Set(["href", "src", "action", "formaction", "xlink:href"]);

/** Whether an address would run a script instead of leading somewhere, after what a browser takes away itself. (html.velt of the server has the same.) */
function runs(el: Element, address: string): boolean {
  const seen = address.replace(/^[\u0000-\u0020]+/, "").replace(/[\t\n\r]/g, "").toLowerCase();
  return seen.startsWith("javascript:") || seen.startsWith("vbscript:") || (seen.startsWith("data:") && el.localName !== "img");
}

const NAME = /^[^\s"'<>/=\u0000-\u001f]+$/;

export function setAttr(el: HTMLElement, name: string, value: unknown): void {
  if (name === "...") {
    for (const [n, v] of Object.entries(value as object)) setAttr(el, n, v);
    return;
  }
  if (!NAME.test(name)) return;
  if (value == null || value === false || (LINKS.has(name) && runs(el, String(value)))) el.removeAttribute(name);
  else if (typeof value === "object") Object.assign(el.style, value);
  else el.setAttribute(name, value === true ? "" : String(value));
}
