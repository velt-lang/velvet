// What a page does with one element's attributes.

const LINKS = new Set(["href", "src", "action", "formaction", "xlink:href"]);

/** Whether an address would run a script instead of leading somewhere, after what a browser takes away itself. (html.velt of the server has the same.) */
function runs(el: Element, address: string): boolean {
  const seen = address.replace(/^[\u0000-\u0020]+/, "").replace(/[\t\n\r]/g, "").toLowerCase();
  return seen.startsWith("javascript:") || seen.startsWith("vbscript:") || (seen.startsWith("data:") && el.localName !== "img");
}

/** What would end a declaration of a style, or the style. */
const ENDS = /[;{}<>]/;

/** A style as an object: what is in `now`, and no longer what only `was` had. What somebody else gave the element stays. */
function setStyle({ style }: HTMLElement, now: Record<string, unknown>, was: Record<string, unknown>): void {
  for (const name in { ...was, ...now }) {
    const value = now[name];
    if (value === was[name]) continue;
    // (`--gapX` is another one than `--gap-x`.)
    const css = name.startsWith("--") ? name : name.replace(/[A-Z]/g, (c) => `-${c.toLowerCase()}`);
    const text = value == null ? "" : String(value), plain = text.replace(/\s*!important$/, "");
    // First away: what a browser doesn't understand would leave the old one.
    style.removeProperty(css);
    if (!ENDS.test(text)) style.setProperty(css, plain, plain === text ? "" : "important");
  }
}

/** One that came out of a spread may have any name: "" for one that can't stand in a tag, or whose text a browser would run. (As the server's `safeName`.) */
function safe(name: string): string {
  const small = name.toLowerCase();
  return !/^[^\s"'<>/=\u0000-\u001f]+$/.test(name) || small.startsWith("on") || small === "srcdoc" ? "" : LINKS.has(small) ? small : name;
}

const fields = (v: unknown): Record<string, unknown> => (typeof v === "object" && v !== null ? (v as Record<string, unknown>) : {});

/** `was`: what the last render gave. */
export function setAttr(el: HTMLElement, name: string, value: unknown, was: unknown): void {
  if (name === "...") {
    const now = fields(value), old = fields(was);
    for (const n in { ...old, ...now }) if (now[n] !== old[n] && safe(n) !== "") setAttr(el, safe(n), now[n], old[n]);
  } else if (name === "style" && typeof value === "object" && value !== null) {
    if (typeof was === "string") el.removeAttribute(name);
    setStyle(el, fields(value), fields(was));
  } else if (value === true) el.setAttribute(name, "");
  else if ((typeof value === "string" && !(LINKS.has(name) && runs(el, value))) || typeof value === "number") el.setAttribute(name, String(value));
  else el.removeAttribute(name);
}
