// What a page does with one attribute of an element.

export const LINKS = new Set(["href", "src", "action", "formaction", "data", "xlink:href"]);

/** What a spread reaches only when the page has it: a style as an object (styled.ts fills it in). */
export const more: { style?: (el: HTMLElement, now: unknown, was?: unknown) => void } = {};

/** Whether an address would run a script instead of leading somewhere, after what a browser takes away itself. (html.velt of the server has the same.) */
function runs(el: Element, address: string): boolean {
  const seen = address.replace(/^[\u0000-\u0020]+/, "").replace(/[\t\n\r]/g, "").toLowerCase();
  return seen.startsWith("javascript:") || seen.startsWith("vbscript:") || (seen.startsWith("data:") && el.localName !== "img");
}

/**
 * What an attribute is for a value, as a server writes it: a text, a number, true. Null: it isn't there. An `aria-…` is read by its text, so a truth is "true" or
 * "false" there: the bare name would be an empty text, which ARIA takes for false. (attributes.velt of the server has the same.)
 */
const textOf = (el: HTMLElement, name: string, value: unknown): string | null =>
  typeof value === "boolean" && /^aria-./i.test(name) ? String(value) : value === true ? "" : typeof value === "number" || (typeof value === "string" && !(LINKS.has(name) && runs(el, value))) ? String(value) : null;

export function setAttr(el: HTMLElement, name: string, value: unknown): void {
  const text = textOf(el, name, value);
  if (text === null) el.removeAttribute(name);
  else el.setAttribute(name, text);
}

/** Whether the server wrote what `setAttr` sets. (`open` may be another one since: somebody has opened it.) */
export function isAttr(el: HTMLElement, name: string, value: unknown): boolean {
  return name === "open" || el.getAttribute(name) === textOf(el, name, value);
}
