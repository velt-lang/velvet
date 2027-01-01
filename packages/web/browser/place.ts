// What a page does with one element's attributes.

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
