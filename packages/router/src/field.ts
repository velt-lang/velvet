// velvet/router: a route's query: what stands after the `?`, each value with its type. What can't be read is the usual value, never an error.

import { chained } from "./chain";
import type { Chain } from "./chain";

/** A field whatever its value is, as a route holds it. */
export abstract class AnyField {
  /** The value that these texts say, all that the address has under the name; the usual one for none, and where it can't be read. */
  abstract given(all: readonly string[]): any;
  /** The texts that say it in an address: none for the usual one. */
  abstract said(value: any): readonly string[];
}

/** A route's field under its name. */
export class Asked {
  readonly name: string;
  readonly field: AnyField;

  constructor(name: string, field: AnyField) {
    this.name = name;
    this.field = field;
  }
}

/** `fields`: as the app gave them to `route`. */
export function askedOf(fields: any): Chain<Asked> | null {
  return chained(Object.keys(fields).map((name) => new Asked(name, fields[name] as AnyField)));
}

/** One value after the `?`: how it is read and written, and what it is when it isn't there or can't be read. That one isn't written. */
export class Field<T> extends AnyField {
  readonly usual: T;
  /** `undefined`: it can't be read. All that the address has under the name, in its order, and one at least. */
  readonly read: (all: readonly string[]) => T | undefined;
  readonly write: (value: T) => string[];

  constructor(
    usual: T,
    read: (all: readonly string[]) => T | undefined,
    write: (value: T) => string[],
  ) {
    super();
    this.usual = usual;
    this.read = read;
    this.write = write;
  }
  given(all: readonly string[]): any {
    // (Not `??`: a field's value may be null.)
    const value = all.length === 0 ? undefined : this.read(all);
    return value === undefined ? this.usual : value;
  }
  said(value: any): readonly string[] {
    const said = this.write(value as T);
    const usual = this.write(this.usual);
    return said.length === usual.length && said.every((x, i) => x === usual[i]) ? [] : said;
  }
}

export function text(usual: string = ""): Field<string> {
  return new Field<string>(usual, (all) => all[0], (value) => [value]);
}

/** Written with a point: "2.5", "-3", "1e3". */
export function number(usual: number = 0): Field<number> {
  return new Field<number>(
    usual,
    ([first]) => {
      return /^-?\d+(\.\d+)?(e[+-]?\d+)?$/i.test(first) && Number.isFinite(Number(first))
        ? Number(first)
        : undefined;
    },
    (value) => [`${value}`],
  );
}

/** "1" and "0"; "true" and "false" are read as well. */
export function flag(usual: boolean = false): Field<boolean> {
  return new Field<boolean>(
    usual,
    ([first]) =>
      (
        first === "1" || first === "true"
          ? true
          : first === "0" || first === "false" ? false : undefined
      ),
    (value) => [value ? "1" : "0"],
  );
}

/** `?tag=a&tag=b`. */
export function texts(): Field<readonly string[]> {
  return new Field<readonly string[]>([], (all) => all, (value) => [...value]);
}

/** One of these; the first is the usual one: `oneOf<"title" | "year">("title", "year")`. (Velt doesn't find the type from two literals by itself yet.) */
export function oneOf<const T extends string>(usual: T, ...others: T[]): Field<T> {
  const all = chained<T>([usual, ...others]);
  const read = ([said]: readonly string[]): T | undefined => {
    for (let one = all; one !== null; one = one.next) {
      if (one.it === said) {
        return one.it;
      }
    }
    return undefined;
  };
  return new Field<T>(usual, read, (value) => [value]);
}

/** All values of the query, for a page. */
export type QueryOf<Q> = { readonly [K in keyof Q]: Q[K] extends Field<infer T> ? T : never };
/** Those that a link says. */
export type SomeOf<Q> = { readonly [K in keyof Q]?: Q[K] extends Field<infer T> ? T : never };

/** `fields`: a route's; what is given has the same names. */
export function readQuery(fields: Chain<Asked> | null, search: string): Record<string, any> {
  const found: Record<string, any> = {};
  const given = new URLSearchParams(search);
  for (let one = fields; one !== null; one = one.next) {
    const { name, field } = one.it;
    found[name] = field.given(given.getAll(name));
  }
  return found;
}

/** In the order of the route's fields, so that one place has one address; without what is as usual. */
export function writeQuery(fields: Chain<Asked> | null, values: any): string {
  const out = new URLSearchParams();
  for (let one = fields; one !== null; one = one.next) {
    const { name, field } = one.it;
    // (Its own alone: in a page every object has a `constructor`, which nobody gave.)
    const value: any = Object.hasOwn(values, name) ? values[name] : undefined;
    for (const x of value === undefined ? [] : field.said(value)) {
      out.append(name, x);
    }
  }
  return out.toString();
}
