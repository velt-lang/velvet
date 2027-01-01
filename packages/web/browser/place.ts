// What a page does with one attribute of an element.

export const LINKS = new Set(["href", "src", "action", "formaction", "data", "xlink:href"]);

/** What a spread reaches only when the page has it: a style as an object (styled.ts fills it in). */
export const more: { style?: (el: HTMLElement, now: unknown, was?: unknown) => void } = {};

declare const __DEV__: boolean;

/** What a development build has said already: each tag, attribute and reason once. */
const said = new Set<string>();

/**
 * Whether an address would run a script instead of leading somewhere, after what a browser takes away itself. (html.velt of the server has the same.) A
 * development build says why it is left out, once, in the words of the server's log, and never the address, which may be anybody's.
 */
function runs(el: Element, name: string, address: string): boolean {
  const seen = address.replace(/^[\u0000-\u0020]+/, "").replace(/[\t\n\r]/g, "").toLowerCase();
  const data = seen.startsWith("data:") && el.localName !== "img", is = data || seen.startsWith("javascript:") || seen.startsWith("vbscript:");
  if (__DEV__ && is) {
    const line = `velvet/web: <${el.localName} ${name}> was left out: ${data ? "a data: address, which only an img may have" : "an address that would run a script"}`;
    if (!said.has(line)) console.warn(line);
    said.add(line);
  }
  return is;
}

/**
 * What an attribute is for a value, as a server writes it: a text, a number, true. Null: it isn't there. An `aria-…` is read by its text, so a truth is "true" or
 * "false" there: the bare name would be an empty text, which ARIA takes for false. (attributes.velt of the server has the same.)
 */
const textOf = (el: HTMLElement, name: string, value: unknown): string | null =>
  typeof value === "boolean" && /^aria-./i.test(name) ? String(value) : value === true ? "" : typeof value === "number" || (typeof value === "string" && !(LINKS.has(name) && runs(el, name, value))) ? String(value) : null;

export function setAttr(el: HTMLElement, name: string, value: unknown): void {
  const text = textOf(el, name, value);
  if (text === null) el.removeAttribute(name);
  else el.setAttribute(name, text);
}

/** Whether the server wrote what `setAttr` sets. (`open` may be another one since: somebody has opened it.) */
export function isAttr(el: HTMLElement, name: string, value: unknown): boolean {
  return name === "open" || el.getAttribute(name) === textOf(el, name, value);
}
