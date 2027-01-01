// router (internal): a route's path taken apart, and an address's path beside it.

import { ownPath } from "velvet/core";
import { DEV } from "velvet/core/target";

/** `text`: what stands there, or the param's name. "rest": all that is left, one part at least. */
export type Part = { readonly kind: "fixed" | "one" | "rest"; readonly text: string };

const PARAM = /^:([A-Za-z_][A-Za-z0-9_]*)(\*?)$/;

/** The parts of a route's path; throws for what none may be. (One rule for both halves of `#form`.) */
export function partsOf(path: string): Part[] {
  // (The numbers, for a page's script that is released, which has no long texts: docs/epics/E38-router.md.)
  const why = (what: string): Error => new Error(`route: "${path}" ${what}`);
  if (/[?#%]/.test(path) || ownPath(path.replaceAll(" ", "%20")) === null) {
    throw why(
      !DEV
        ? "1"
        : path.startsWith("/") && !path.startsWith("//")
          ? "has something in it that no path has; it is written as one reads it, without a query"
          : "has to begin with one \"/\"",
    );
  }
  const parts: Part[] = [];
  for (const part of path === "/" ? [] : path.slice(1).split("/")) {
    if (part === "") {
      throw why(DEV ? "has an empty part, or a \"/\" at its end" : "2");
    }
    if (parts.at(-1)?.kind === "rest") {
      throw why(DEV ? "has something after what takes all the rest" : "3");
    }
    const param = PARAM.exec(part);
    if (param === null) {
      if (/[:*]/.test(part)) {
        throw why(
          !DEV
            ? "4"
            : part.startsWith(":")
              ? `has a param whose name can't be: "${part}"`
              : "has a pattern that isn't known: \":name\" is a whole part, \":name*\" all the rest",
        );
      }
      parts.push({ kind: "fixed", text: part });
      continue;
    }
    const name = param[1];
    if (parts.some((p) => p.kind !== "fixed" && p.text === name)) {
      throw why(DEV ? `has two params "${name}"` : "5");
    }
    parts.push({ kind: param[2] === "*" ? "rest" : "one", text: name });
  }
  return parts;
}

/** A param as parts of a path; null: none can have it. One rule for reading and for writing, or an address would be read that `to` can't write. */
export function piecesOf(kind: string, value: string): string[] | null {
  const pieces = kind === "rest" ? value.split("/") : [value];
  return pieces.includes("") ? null : pieces;
}

/** The order of a table's lines, as `Form.order` says it. */
export function orderOf(parts: readonly Part[]): string {
  return parts
    .map(({ kind, text }) => kind === "fixed" ? `!${text}` : kind === "one" ? "}" : "~")
    .join("/");
}

/** What may stand nowhere in an address, after the "?" neither: it is sent on in a header, `Location`. */
const CONTROL = /[\u0000-\u001f\u007f-\u009f\u2028\u2029]/;

/** An address in its pieces. `parts`: decoded. */
export type Address = {
  readonly parts: readonly string[];
  /** Its one form, when it had other slashes than that, with the signs encoded as they came; else "". */
  readonly to: string;
  /** Without its "?". */
  readonly search: string;
  /** With its "#". */
  readonly hash: string;
};

/** Null: it can't be decoded, or isn't an address of this app. */
export function readPath(address: string): Address | null {
  if (CONTROL.test(address)) {
    return null;
  }
  const [before, hash] = cutAt(address, "#");
  const [given, ask] = cutAt(before, "?");
  if (ownPath(given) === null) {
    return null;
  }
  const raw = given.split("/").filter((p) => p !== "");
  const path = `/${raw.join("/")}`;
  const to = path === given ? "" : path + ask + hash;
  return { parts: raw.map((p) => decodeURIComponent(p)), to, search: ask.slice(1), hash };
}

/** What stands before the first `sign`, and the rest with it. */
function cutAt(all: string, sign: string): [string, string] {
  const at = all.indexOf(sign);
  return at < 0 ? [all, ""] : [all.slice(0, at), all.slice(at)];
}
