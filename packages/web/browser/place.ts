// What a page does with one attribute of an element.

export const LINKS = new Set(["href", "src", "action", "formaction", "xlink:href"]);

/** Whether an address would run a script instead of leading somewhere, after what a browser takes away itself. (html.velt of the server has the same.) */
function runs(el: Element, address: string): boolean {
  const seen = address.replace(/^[\u0000-\u0020]+/, "").replace(/[\t\n\r]/g, "").toLowerCase();
  return seen.startsWith("javascript:") || seen.startsWith("vbscript:") || (seen.startsWith("data:") && el.localName !== "img");
}

/** What an attribute is for a value, as a server writes it: a text, a number, true. Null: it isn't there. */
const textOf = (el: HTMLElement, name: string, value: unknown): string | null =>
  value === true ? "" : typeof value === "number" || (typeof value === "string" && !(LINKS.has(name) && runs(el, value))) ? String(value) : null;

export function setAttr(el: HTMLElement, name: string, value: unknown): void {
  const text = textOf(el, name, value);
  if (text === null) el.removeAttribute(name);
  else el.setAttribute(name, text);
}

/** Whether the server wrote what `setAttr` sets. (`open` may be another one since: somebody has opened it.) */
export function isAttr(el: HTMLElement, name: string, value: unknown): boolean {
  const there = el.getAttribute(name);
  return there === value || name === "open" || there === textOf(el, name, value);
}
