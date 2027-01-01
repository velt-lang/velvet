// router (internal): a route's path taken apart, and an address's path beside it.

import { ownPath } from "velvet/core";
import { DEV } from "velvet/core/target";

/** `text`: what stands there, or the param's name. "rest": all that is left, one part at least. */
export type Part = { readonly kind: "fixed" | "one" | "rest"; readonly text: string };

const NAME = /^[A-Za-z_][A-Za-z0-9_]*$/;

/** A route's path. It is made once, when the program starts, and never changes. */
export class Form {
  readonly path: string;
  readonly parts: readonly Part[];

  /** Throws for what no route's path may be. */
  constructor(path: string) {
    this.path = path;
    // (The numbers, for a page's script that is released, which has no long texts: docs/epics/E38-router.md.)
    const why = (what: string): Error => new Error(`route: "${path}" ${what}`);
    if (!path.startsWith("/") || path.startsWith("//")) {
      throw why(DEV ? "has to begin with one \"/\"" : "1");
    }
    if (/[?#%]/.test(path) || ownPath(path.replaceAll(" ", "%20")) === null) {
      throw why(
        DEV
          ? "has something in it that no path has; it is written as one reads it, without a query"
          : "2",
      );
    }
    const parts: Part[] = [];
    for (const part of path === "/" ? [] : path.slice(1).split("/")) {
      if (part === "") {
        throw why(DEV ? "has an empty part, or a \"/\" at its end" : "3");
      }
      if (parts.at(-1)?.kind === "rest") {
        throw why(DEV ? "has something after what takes all the rest" : "4");
      }
      if (!part.startsWith(":")) {
        if (/[:*]/.test(part)) {
          throw why(
            DEV
              ? "has a pattern that isn't known: \":name\" is a whole part, \":name*\" all the rest"
              : "5",
          );
        }
        parts.push({ kind: "fixed", text: part });
        continue;
      }
      const rest = part.endsWith("*");
      const name = rest ? part.slice(1, -1) : part.slice(1);
      if (!NAME.test(name)) {
        throw why(DEV ? `has a param whose name can't be: "${part}"` : "6");
      }
      if (parts.some((p) => p.kind !== "fixed" && p.text === name)) {
        throw why(DEV ? `has two params "${name}"` : "7");
      }
      parts.push({ kind: rest ? "rest" : "one", text: name });
    }
    this.parts = parts;
  }

  /** Whether each part of `outer` stands here in the same place, a param under the same name. */
  begins(outer: Form): boolean {
    return outer.parts.length <= this.parts.length &&
      outer.parts.every(
        ({ kind, text }, i) => this.parts[i].kind === kind && this.parts[i].text === text,
      );
  }

  /** The params, when this path is the beginning of these parts; else null, also for params that no address is written for. */
  beginning(of: readonly string[]): Record<string, string> | null {
    const found: Record<string, string> = {};
    for (let i = 0; i < this.parts.length; i++) {
      const { kind, text } = this.parts[i];
      if (i >= of.length || (kind === "fixed" && of[i] !== text)) {
        return null;
      }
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
    const parts: string[] = [];
    for (const { kind, text } of this.parts) {
      if (kind === "fixed") {
        parts.push(encodeURIComponent(text));
        continue;
      }
      // (Nothing is given for a path that wasn't written out where `route` was called: its type has no params then.)
      const value: any = (params ?? {})[text];
      if (typeof value !== "string" || value === "") {
        throw this.#wrong(DEV ? `its param "${text}" is empty` : "8");
      }
      const pieces = piecesOf(kind, value as string);
      if (pieces === null) {
        throw this.#wrong(
          DEV ? `"${text}" has a "/" at its begin or end, or two side by side` : "9",
        );
      }
      parts.push(...pieces.map((p) => encodeURIComponent(p)));
    }
    const path = `/${parts.join("/")}`;
    // ("." and "..", a backslash, a control character: no browser leaves them as they are.)
    if (ownPath(path) === null) {
      throw this.#wrong(DEV ? "no address can have these params" : "10");
    }
    return path;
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

/** An address in its pieces. `parts`: decoded. `path`: in its one form, with the signs encoded as they came. */
export type Address = {
  readonly parts: readonly string[];
  readonly path: string;
  /** Whether it had other slashes than its one form. */
  readonly bent: boolean;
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
  const cut = address.indexOf("#");
  const [before, hash] = cut < 0 ? [address, ""] : [address.slice(0, cut), address.slice(cut)];
  const ask = before.indexOf("?");
  const [given, search] = ask < 0 ? [before, ""] : [before.slice(0, ask), before.slice(ask + 1)];
  if (ownPath(given) === null) {
    return null;
  }
  const raw = given.split("/").filter((p) => p !== "");
  const path = `/${raw.join("/")}`;
  return { parts: raw.map((p) => decodeURIComponent(p)), path, bent: path !== given, search, hash };
}
