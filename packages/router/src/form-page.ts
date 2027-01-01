// router (internal): a route's path taken apart, for a page: the half of `#form` that a page's script has. Its parts are a list. (A server's half: form.velt.)

import { ownPath } from "velvet/core";
import { DEV } from "velvet/core/target";
import { orderOf, partsOf, piecesOf } from "./path";
import type { Part } from "./path";

/** A route's path. It is made once, when the program starts, and never changes. */
export class Form {
  readonly path: string;
  readonly #parts: readonly Part[];
  /**
   * The order of a table: in the same place what is fixed comes before a param, and a param before the rest. Two with the same one have the same
   * addresses.
   */
  readonly order: string;

  /** Throws for what no route's path may be. */
  constructor(path: string) {
    this.path = path;
    this.#parts = partsOf(path);
    this.order = orderOf(this.#parts);
  }

  /** The params of this path out of `all`, which may have those of paths further in too. */
  own(all: Record<string, string>): Record<string, string> {
    const own: Record<string, string> = {};
    for (const { kind, text } of this.#parts) {
      if (kind !== "fixed") {
        own[text] = all[text];
      }
    }
    return own;
  }

  /** Whether each part of `outer` stands here in the same place, a param under the same name. */
  begins(outer: Form): boolean {
    return outer.#parts.length <= this.#parts.length &&
      outer.#parts.every(
        ({ kind, text }, i) => this.#parts[i].kind === kind && this.#parts[i].text === text,
      );
  }

  /**
   * The params that these parts of an address say; null when they aren't of this path, also for params that no address is written for. `more`: there may be
   * some after it.
   */
  read(of: readonly string[], more: boolean): Record<string, string> | null {
    const parts = this.#parts;
    if (!more && of.length > parts.length && parts.at(-1)?.kind !== "rest") {
      return null;
    }
    // (A loop of its own, without an object: a server asks many lines of the table that don't fit.)
    for (let i: number = 0; i < parts.length; i++) {
      if (i >= of.length || parts[i].kind === "fixed" && parts[i].text !== of[i]) {
        return null;
      }
    }
    const found: Record<string, string> = {};
    for (let i: number = 0; i < parts.length; i++) {
      const { kind, text } = parts[i];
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
    for (const { kind, text } of this.#parts) {
      if (kind === "fixed") {
        parts.push(encodeURIComponent(text));
        continue;
      }
      // (Nothing is given for a path that wasn't written out where `route` was called: its type has no params then.)
      const value: any = (params ?? {})[text];
      if (typeof value !== "string" || value === "") {
        throw this.#wrong(DEV ? `its param "${text}" is empty` : "6");
      }
      const pieces = piecesOf(kind, value as string);
      if (pieces === null) {
        throw this.#wrong(
          DEV ? `"${text}" has a "/" at its begin or end, or two side by side` : "7",
        );
      }
      parts.push(...pieces.map((p) => encodeURIComponent(p)));
    }
    const path = `/${parts.join("/")}`;
    // ("." and "..", a backslash, a control character: no browser leaves them as they are.)
    if (ownPath(path) === null) {
      throw this.#wrong(DEV ? "no address can have these params" : "8");
    }
    return path;
  }

  #wrong(what: string): RangeError {
    return new RangeError(`route "${this.path}": ${what}`);
  }
}
