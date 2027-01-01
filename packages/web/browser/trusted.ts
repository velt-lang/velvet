// HTML that a program's author vouches for, as a tag's content: `<article html={trustedHtml(post.html)} />`. Only a page with an `html` in its JSX, or that
// calls `trustedHtml`, has this in its script.

/**
 * A text that stands in the page as the HTML it is. Nothing cleans it: what a visitor wrote needs a sanitizer first. Only `trustedHtml` makes one: a text,
 * or an object out of a request's JSON with the same fields, is none.
 */
export class TrustedHtml {
  readonly #text: string;
  constructor(text: string) {
    this.#text = text;
  }
  get text(): string {
    return this.#text;
  }
  /** For a tag whose `html` came out of a spread (style.ts, which knows nothing else of this file): `now`, this or none, is the element's from now on. */
  into(el: HTMLElement, now: unknown, found: boolean): void {
    // (What is no made one is none here: a text is the spread's attribute, and another object nothing.)
    const next = TrustedHtml.of(now) === null ? null : now, was = spread.get(el);
    if (was !== undefined) was.give(next);
    else if (TrustedHtml.of(this) !== null) spread.set(el, rawHtml(el, next, found));
  }
  /** The HTML of what `trustedHtml` made; null for anything else. */
  static of(v: unknown): string | null {
    return typeof v === "object" && v !== null && #text in v ? v.#text : null;
  }
}

/** Vouches for `text` as HTML. A script in it doesn't run when a page sets it; in what a server wrote a browser runs it, unless the page's policy says no. */
export const trustedHtml = (text: string): TrustedHtml => new TrustedHtml(text);

/** The tags that can't have it: what is in them is no HTML for a browser, or they have no end; a select's is its `model`'s. (raw.velt of the server has the same list: run.mjs compares them.) */
const REFUSES = /^(script|style|textarea|title|template|noscript|iframe|select|area|base|br|col|embed|hr|img|input|link|meta|source|track|wbr)$/;

function write(el: HTMLElement, text: string): void {
  try {
    el.innerHTML = text;
  } catch (e) {
    // The page's policy (`require-trusted-types-for 'script'`) takes no text as HTML, and it is the page's to say who may: nothing here makes a policy.
    throw new Error(
      `html: this page's policy of Trusted Types refuses a text as HTML, and no default policy of the page lets it through: make one, trustedTypes.createPolicy("default", { createHTML: … }), or take the rule out of the page's Content-Security-Policy (${e})`,
    );
  }
}

/**
 * What `html` says, on `el`. `found`: a server wrote it, and it is left as it stands: a browser may have mended its markup, so nothing is compared. A later
 * value is written only when its text is another. What is no `trustedHtml(…)` is refused, a text too; none at all leaves the tag empty.
 */
export function rawHtml(el: HTMLElement, v: unknown, found = false): { give(v: unknown): void; end(): void } {
  if (REFUSES.test(el.localName)) throw new Error(`html: a <${el.localName}> can't have it: what is in one is no HTML for a browser, or it has no end`);
  let last: string | null = null;
  const give = (v: unknown, found = false): void => {
    const text = TrustedHtml.of(v);
    if (text === null && v != null) throw new Error(`html: only what trustedHtml(…) made is written as HTML, and this is ${typeof v === "object" ? "another object" : `a ${typeof v}`}`);
    if (text !== last && !found) write(el, text ?? "");
    last = text;
  };
  give(v, found);
  return { give, end: (): void => {} };
}

/** The elements whose `html` came out of a spread. */
const spread = new WeakMap<HTMLElement, { give(v: unknown): void }>();
