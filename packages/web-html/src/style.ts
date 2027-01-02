// web/html: which values and names of a style are whole. For both halves: a server writes a style as one text, where what isn't whole would go on into the
// next property; a page sets each property by itself, and has to leave out the same ones. Velt and the page's bundler read this one file.

/** Whether `name` is the name of a property and nothing else: letters, digits, `-` and `_`. */
export function isProperty(name: string): boolean {
  for (let i = 0; i < name.length; i++) {
    const c = name.charCodeAt(i);
    const letter = (c >= 97 && c <= 122) || (c >= 65 && c <= 90);
    if (!letter && !(c >= 48 && c <= 57) && c !== 45 && c !== 95) {
      return false;
    }
  }
  return name.length > 0;
}

/** Whether a sign may begin, end or hide something in CSS: a line's end, `"`, `'`, `(`, `)`, `/`, `;`, `<`, `>`, `[`, `\`, `]`, `{`, `}`. */
function means(c: number): boolean {
  return c < 64
    ? c === 34 ||
      (c >= 39 && c <= 41) ||
      c === 47 ||
      c === 59 ||
      c === 60 ||
      c === 62 ||
      (c >= 10 && c <= 13)
    : (c >= 91 && c <= 93) || c === 123 || c === 125;
}

/**
 * Whether a value ends where it is written to end: no quote or bracket is open then, none is closed that wasn't opened, and no comment begins.
 * Not whole either, though CSS has a use for it: `;`, `<`, `>`, `{` and `}` anywhere, a backslash outside of quotes, which can spell `url`, and a quote or a
 * bracket in a `url(…)` without quotes, where they mean something else.
 */
export function isWhole(value: string): boolean {
  let from = 0;
  while (from < value.length && !means(value.charCodeAt(from))) {
    from += 1;
  }
  return from === value.length || closes(value, from);
}

/** The brackets that are open are the digits of one number, 1 for `(` and 2 for `[`, the last one lowest. Nobody writes more than 9 into each other. */
function closes(value: string, from: number): boolean {
  let open = 0;
  let quote = 0;
  let escaped = false;
  let address = false;
  for (let i = from; i < value.length; i++) {
    const c = value.charCodeAt(i);
    if (c === 59 || c === 60 || c === 62 || c === 123 || c === 125) {
      return false;
    }
    if (escaped) {
      escaped = false;
    } else if (quote !== 0) {
      // (A line's end ends the text too.)
      if (c >= 10 && c <= 13) {
        return false;
      }
      escaped = c === 92;
      quote = c === quote ? 0 : quote;
    } else if (c === 92 || (c === 47 && value.charAt(i + 1) === "*")) {
      return false;
    } else if (address && (c === 34 || c === 39 || c === 40 || c === 91)) {
      return false;
    } else if (c === 34 || c === 39) {
      quote = c;
    } else if (c === 40 || c === 91) {
      address = c === 40 && isAddress(value, i);
      open = open * 10 + (c === 40 ? 1 : 2);
    } else if (c === 41 || c === 93) {
      if (open % 10 !== (c === 41 ? 1 : 2)) {
        return false;
      }
      open = Math.floor(open / 10);
      address = false;
    }
    if (open > 999999999) {
      return false;
    }
  }
  return open === 0 && quote === 0 && !escaped;
}

/** What CSS takes for a space, and no other: `trim` takes more away. */
function isSpace(c: number): boolean {
  return c === 32 || c === 9 || c === 10 || c === 12 || c === 13;
}

/** Whether the bracket at `at` begins an address without quotes: `url(a.png`. */
function isAddress(value: string, at: number): boolean {
  if (value.slice(at < 3 ? 0 : at - 3, at).toLowerCase() !== "url") {
    return false;
  }
  let from = at + 1;
  while (from < value.length && isSpace(value.charCodeAt(from))) {
    from += 1;
  }
  const first = value.charAt(from);
  return first !== "\"" && first !== "'";
}
