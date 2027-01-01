// What a page does with one attribute of an element.

export const LINKS = new Set(["href", "src", "action", "formaction", "xlink:href"]);

/** Whether an address would run a script instead of leading somewhere, after what a browser takes away itself. (html.velt of the server has the same.) */
function runs(el: Element, address: string): boolean {
  const seen = address.replace(/^[\u0000-\u0020]+/, "").replace(/[\t\n\r]/g, "").toLowerCase();
  return seen.startsWith("javascript:") || seen.startsWith("vbscript:") || (seen.startsWith("data:") && el.localName !== "img");
}

/** What a server would write, and nothing for anything else: a text, a number, true. */
export function setAttr(el: HTMLElement, name: string, value: unknown): void {
  if (value === true) el.setAttribute(name, "");
  else if ((typeof value === "string" && !(LINKS.has(name) && runs(el, value))) || typeof value === "number") el.setAttribute(name, String(value));
  else el.removeAttribute(name);
}
