// router (internal): a route's path taken apart, and an address's path beside it.

import { ownPath } from "velvet/core";
import { DEV } from "velvet/core/target";

/**
 * `text`: what stands there, or the param's name. "rest": all that is left, one part at least. `written`: what is fixed as an address has it, with its "/", encoded once as
 * it never changes; "" for a param.
 */
export class Part {
  readonly kind: "fixed" | "one" | "rest";
  readonly text: string;
  readonly written: string;
  readonly next: Part | null;

  constructor(kind: "fixed" | "one" | "rest", text: string, written: string, next: Part | null) {
    this.kind = kind;
    this.text = text;
    this.written = written;
    this.next = next;
  }
}

const PARAM = /^:([A-Za-z_][A-Za-z0-9_]*)(\*?)$/;

/** A route's path. It is made once, when the program starts, and never changes. */
export class Form {
  readonly path: string;
  readonly parts: Part | null;
  readonly count: number;
  /** Whether the last takes all the rest. */
  readonly rest: boolean;
  /**
   * The order of a table: in the same place what is fixed comes before a param, and a param before the rest. Two with the same one have the same
   * addresses.
   */
  readonly order: string;
  /** Each part's kind and text with a "/" after it: one path begins as another does when its own begins with the other's. */
  readonly #shape: string;

  /** Throws for what no route's path may be. */
  constructor(path: string) {
    this.path = path;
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
    const parts: { kind: "fixed" | "one" | "rest"; text: string; written: string }[] = [];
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
        parts.push({ kind: "fixed", text: part, written: `/${encodeURIComponent(part)}` });
        continue;
      }
      const name = param[1];
      if (parts.some((p) => p.kind !== "fixed" && p.text === name)) {
        throw why(DEV ? `has two params "${name}"` : "5");
      }
      parts.push({ kind: param[2] === "*" ? "rest" : "one", text: name, written: "" });
    }
    let first: Part | null = null;
    for (let i: number = parts.length - 1; i >= 0; i--) {
      first = new Part(parts[i].kind, parts[i].text, parts[i].written, first);
    }
    this.parts = first;
    this.count = parts.length;
    this.rest = parts.at(-1)?.kind === "rest";
    this.#shape = parts.map(({ kind, text }) => `${kind}${text}/`).join("");
    this.order = parts
      .map(({ kind, text }) => kind === "fixed" ? `!${text}` : kind === "one" ? "}" : "~")
      .join("/");
  }

  /** Whether each part of `outer` stands here in the same place, a param under the same name. */
  begins(outer: Form): boolean {
    return this.#shape.startsWith(outer.#shape);
  }

  /**
   * The params that these parts of an address say; null when they aren't of this path, also for params that no address is written for. `more`: there may be
   * some after it.
   */
  read(of: readonly string[], more: boolean): Record<string, string> | null {
    if (!more && of.length > this.count && !this.rest) {
      return null;
    }
    // (A loop of its own, without an object: a server asks many lines of the table that don't fit.)
    let i: number = 0;
    for (let part = this.parts; part !== null; part = part.next) {
      if (i >= of.length || part.kind === "fixed" && part.text !== of[i]) {
        return null;
      }
      i += 1;
    }
    const found: Record<string, string> = {};
    i = 0;
    for (let part = this.parts; part !== null; part = part.next) {
      const { kind, text } = part;
      if (kind !== "fixed") {
        const value = kind === "rest" ? of.slice(i).join("/") : of[i];
        if (piecesOf(kind, value) === null) {
          return null;
        }
        found[text] = value;
      }
      i += 1;
    }
    return found;
  }

  /** The path for these params, encoded. Throws where another address, or none, would come of it. */
  write(params: any): string {
    let path = "";
    for (let part = this.parts; part !== null; part = part.next) {
      const { kind, text, written: fixed } = part;
      if (fixed !== "") {
        path += fixed;
      } else {
        // (Nothing is given for a path that wasn't written out where `route` was called: its type has no params then.)
        const value: any = params?.[text];
        if (typeof value !== "string" || value === "") {
          throw this.#wrong(DEV ? `its param "${text}" is empty` : "6");
        }
        // (One part is most params: no list is made for it.)
        const written =
          kind === "one"
            ? encodeURIComponent(value as string)
            : piecesOf(kind, value as string)?.map(encodeURIComponent).join("/");
        if (written === undefined) {
          throw this.#wrong(
            DEV ? `"${text}" has a "/" at its begin or end, or two side by side` : "7",
          );
        }
        path += `/${written}`;
        // ("." and "..", a backslash, a control character: no browser leaves them as they are. Asked of the path as far as it is written: what is fixed in it
        // was asked when the route was made. A param that the encoding left as it was, without a dot, is letters, digits and signs that nobody reads
        // otherwise: most are so, and they aren't asked.)
        if ((written !== value || written.includes(".")) && ownPath(path) === null) {
          throw this.#wrong(DEV ? "no address can have these params" : "8");
        }
      }
    }
    return path || "/";
  }

  #wrong(what: string): RangeError {
    return new RangeError(`route "${this.path}": ${what}`);
  }
}

/** A param as parts of a path; null: none can have it. One rule for reading and for writing, or an address would be read that `to` can't write. */
function piecesOf(kind: string, value: string): string[] | null {
  const pieces = kind === "rest" ? value.split("/") : [value];
  return pieces.includes("") ? null : pieces;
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
  return { parts: raw.map(decodeURIComponent), to, search: ask.slice(1), hash };
}

/** What stands before the first `sign`, and the rest with it. */
function cutAt(all: string, sign: string): [string, string] {
  const at = all.indexOf(sign);
  return at < 0 ? [all, ""] : [all.slice(0, at), all.slice(at)];
}
