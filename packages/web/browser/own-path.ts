// The page's: packages/core/src/own-path.velt has the reasons, and its tests run on this file too (common/page/signals.mjs).

/** How often an address may be encoded, one in another's in another's. */
const TURNS = 4;

/** What a browser takes away or reads otherwise, wherever it stands: control characters, line ends, a backslash. (A space only in front, where none can be.) */
function odd(text: string): boolean {
  for (let i = 0; i < text.length; i++) {
    const c = text.charCodeAt(i);
    if (
      c < 32 || (c >= 127 && c <= 159) || c === 0x2028 || c === 0x2029 || c === 0xfeff || c === 92
    ) {
      return true;
    }
  }
  return false;
}

/** Whether the path is written as one must be: `%zz` and `%ff` alone are no text. */
function sound(path: string): boolean {
  try {
    return decodeURIComponent(path).length > 0;
  } catch (e) {
    return false;
  }
}

/** `path` with its signs up to `%7f` decoded once, as anybody on the way might. (A `%` that begins nothing stays: "/100%25" is "/100%" then.) */
function decoded(path: string): string {
  return path.replace(/%([0-7][0-9a-f])/gi, (all, hex) => String.fromCharCode(parseInt(hex, 16)));
}

/**
 * `address` itself when it is a path of this app, "/books?page=2#top", else null. Refused, never mended: another origin, any scheme, `//host` and `/\host` and
 * whatever mix of slashes, a path that isn't from the root, control characters and backslashes, all of these also when they are written as `%2f`,
 * however often encoded (more than four times is refused by itself), and a space that isn't encoded. After `?` and `#` anything goes that can stand in an address: it leads nowhere by itself.
 */
export function ownPath(address: string): string | null {
  if (!address.startsWith("/") || odd(address) || address.includes(" ")) {
    return null;
  }
  const end = address.search(/[?#]/);
  let path = end < 0 ? address : address.slice(0, end);
  if (!sound(path)) {
    return null;
  }
  // Decoded until nothing changes: somebody on the way may decode it once more. (Never oftener than an honest
  // address takes: each turn reads all of it, and a stranger can write one that takes as many turns as it is long.)
  for (let turn = 0; turn <= TURNS; turn++) {
    if (path.startsWith("//") || odd(path)) {
      return null;
    }
    // "/./" and "/x/../" are taken away by a browser, and what is left may begin with two slashes.
    if (path.split("/").some((part) => part === "." || part === "..")) {
      return null;
    }
    const next = decoded(path);
    if (next === path) {
      return address;
    }
    path = next;
  }
  return null;
}
