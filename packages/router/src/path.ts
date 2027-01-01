// router (internal): a route's path taken apart, and an address's path beside it.

import { ownPath } from "velvet/core";
import { DEV } from "velvet/core/target";

/**
 * One part of a route's path, and what comes after it. `text`: what stands there, or the param's name. "rest": all that is left, one part at least.
 * (A chain, and no list: a route is a constant that every request of a server reads, and a list in it is counted by each of them.)
 */
export class Part {
  readonly kind: "fixed" | "one" | "rest";
  readonly text: string;
  readonly next: Part | null;
  /** What is fixed as an address has it, with its "/": encoded once, as it never changes. "" for a param. */
  readonly written: string;

  constructor(kind: "fixed" | "one" | "rest", text: string, next: Part | null) {
    this.kind = kind;
    this.text = text;
    this.next = next;
    this.written = kind === "fixed" ? `/${encodeURIComponent(text)}` : "";
  }
}

const PARAM = /^:([A-Za-z_][A-Za-z0-9_]*)(\*?)$/;

/** A route's path. It is made once, when the program starts, and never changes. */
export class Form {
  readonly path: string;
  /** Its parts from the first on; null: it is "/". */
  readonly first: Part | null;
  /** How many there are. */
  readonly count: number;
  /** Whether the last one takes all the rest. */
  readonly open: boolean;
  /**
   * The order of a table: in the same place what is fixed comes before a param, and a param before the rest. Two with the same one have the same
   * addresses.
   */
  readonly order: string;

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
    // (Only while it is read: what is kept is the chain.)
    const parts: { kind: "fixed" | "one" | "rest"; text: string }[] = [];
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
    let first: Part | null = null;
    for (let i: number = parts.length - 1; i >= 0; i--) {
      first = new Part(parts[i].kind, parts[i].text, first);
    }
    this.first = first;
    this.count = parts.length;
    this.open = parts.at(-1)?.kind === "rest";
    this.order = parts
      .map(({ kind, text }) => kind === "fixed" ? `!${text}` : kind === "one" ? "}" : "~")
      .join("/");
  }

  /** Whether each part of `outer` stands here in the same place, a param under the same name. */
  begins(outer: Form): boolean {
    let own = this.first;
    for (let o = outer.first; o !== null; o = o.next) {
      if (own === null || own.kind !== o.kind || own.text !== o.text) {
        return false;
      }
      own = own.next;
    }
    return true;
  }

  /**
   * The params that these parts of an address say; null when they aren't of this path, also for params that no address is written for. `more`: there may be
   * some after it.
   */
  read(of: readonly string[], more: boolean): Record<string, string> | null {
    if (!more && of.length > this.count && !this.open) {
      return null;
    }
    // (A loop of its own, without an object: a server asks many lines of the table that don't fit.)
    let i: number = 0;
    for (let p = this.first; p !== null; p = p.next) {
      if (i >= of.length || p.kind === "fixed" && p.text !== of[i]) {
        return null;
      }
      i++;
    }
    const found: Record<string, string> = {};
    i = -1;
    for (let p = this.first; p !== null; p = p.next) {
      const { kind, text } = p;
      i++;
      if (kind !== "fixed") {
        const value = kind === "rest" ? of.slice(i).join("/") : of[i];
        if (piecesOf(kind, value) === null) {
          return null;
        }
        found[text] = value;
      }
    }
    return found;
  }

  /** The path for these params, encoded. Throws where another address, or none, would come of it. */
  write(params: any): string {
    let path = "";
    for (let p = this.first; p !== null; p = p.next) {
      const { kind, text } = p;
      if (kind === "fixed") {
        path += p.written;
      } else {
        // (Nothing is given for a path that wasn't written out where `route` was called: its type has no params then.)
        const value: any = params?.[text];
        if (typeof value !== "string" || value === "") {
          throw this.#wrong(DEV ? `its param "${text}" is empty` : "6");
        }
        // (One part is most params: no list is made for it.)
        let written = "";
        if (kind === "one") {
          written = encodeURIComponent(value as string);
        } else {
          const pieces = piecesOf(kind, value as string);
          if (pieces === null) {
            throw this.#wrong(
              DEV ? `"${text}" has a "/" at its begin or end, or two side by side` : "7",
            );
          }
          written = pieces.map(encodeURIComponent).join("/");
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
