// web/html: what a text is as the child of a <script> or a <style>. A browser doesn't read such a text as HTML, so it is made harmless in the tag's own way, or
// left out. For both halves: Velt and the page's bundler read this one file, so that a server and a page decide alike.

/** The kinds of a tag's children: not one of these tags; data (a script of a JSON type); a style; a script that runs. */
export const NONE = 0;
export const DATA = 1;
export const STYLE = 2;
export const RUNS = 3;

/**
 * Which kind the children of `tag` are. `type`: a script's type as the source has it; null: none. `fixed`: whether all of the tag's attributes stand in the source;
 * with a spread, or a type that a program worked out, nobody knows what the browser will read, and a script counts as one that runs. A type is compared as a
 * browser does: without case, without what follows a `;`, blanks taken away. Data is JSON alone (`application/json`, `…+json`): in it a `<` stands only inside a
 * text. All else in a script may run or tell the browser what to load.
 */
export function rawKind(tag: string, type: string | null, fixed: boolean): number {
  if (tag === "style") {
    return STYLE;
  }
  if (tag !== "script") {
    return NONE;
  }
  if (!fixed || type === null) {
    return RUNS;
  }
  const end = type.indexOf(";");
  const is = (end < 0 ? type : type.slice(0, end)).trim().toLowerCase();
  return is === "application/json" || is.endsWith("+json") ? DATA : RUNS;
}

/** Whether `<` at `at` could begin a tag or a comment there, or does so with what comes after the text. */
function begins(text: string, at: number): boolean {
  const c = at + 1 < text.length ? text.charCodeAt(at + 1) : 47;
  const letter = (c >= 97 && c <= 122) || (c >= 65 && c <= 90);
  return letter || c === 47 || c === 33 || c === 63;
}

/**
 * Whether a text of a program's source can stand in a script that runs as it is, whatever stands beside it: nothing in it ends the script or begins a comment.
 * (It can't be written in another way, as data can: what a `<` means there only the script knows.)
 */
export function standsInScript(text: string): boolean {
  for (let at = text.indexOf("<"); at >= 0; at = text.indexOf("<", at + 1)) {
    if (begins(text, at)) {
      return false;
    }
  }
  return true;
}

/**
 * A text of data or of a style as it is written, so that a browser reads the same text and nothing else. Data: every `<` as `\u003c` and every `&` as `\u0026`,
 * which are the same signs in a text of JSON; nothing ends the script then, or begins a comment, and inside a picture, where it is read as markup, no `&quot;` ends a text. A style: `\3c ` for a `<` that could begin a tag (before a letter, `/`, `!` or `?`) and for
 * one that ends the text, since inside a picture (`<svg>`, `<math>`) a style is read as markup; `(width < 600px)` and `<=` stay as they are.
 */
export function rawText(kind: number, text: string): string {
  if (kind === DATA) {
    return text.replaceAll("<", "\\u003c").replaceAll("&", "\\u0026");
  }
  if (text.indexOf("<") < 0) {
    return text;
  }
  let out = "";
  let from = 0;
  for (let at = text.indexOf("<"); at >= 0; at = text.indexOf("<", at + 1)) {
    if (begins(text, at)) {
      out += `${text.slice(from, at)}\\3c `;
      from = at + 1;
    }
  }
  return out + text.slice(from);
}
