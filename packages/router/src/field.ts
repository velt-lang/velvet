// velvet/router: a route's query: what stands after the `?`, each value with its type. What can't be read is the usual value, never an error.

/** One value after the `?`: how it is read and written, and what it is when it isn't there or can't be read. That one isn't written. */
export class Field<T> {
  readonly usual: T;
  /** `undefined`: it can't be read. All that the address has under the name, in its order, and one at least. */
  readonly read: (all: readonly string[]) => T | undefined;
  readonly write: (value: T) => string[];

  constructor(
    usual: T,
    read: (all: readonly string[]) => T | undefined,
    write: (value: T) => string[],
  ) {
    this.usual = usual;
    this.read = read;
    this.write = write;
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

/** One of the texts that a field may be, and those after it. */
class Choice<T extends string> {
  readonly value: T;
  readonly next: Choice<T> | null;

  constructor(value: T, next: Choice<T> | null) {
    this.value = value;
    this.next = next;
  }
}

/** One of these; the first is the usual one: `oneOf<"title" | "year">("title", "year")`. (Velt doesn't find the type from two literals by itself yet.) */
export function oneOf<const T extends string>(usual: T, ...others: T[]): Field<T> {
  let all: Choice<T> | null = null;
  for (const other of others) {
    all = new Choice<T>(other, all);
  }
  const first = new Choice<T>(usual, all);
  const read = (given: readonly string[]): T | undefined => {
    for (let one: Choice<T> | null = first; one !== null; one = one.next) {
      if (one.value === given[0]) {
        return one.value;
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
export function readQuery(fields: any, search: string): Record<string, any> {
  const found: Record<string, any> = {};
  const given = new URLSearchParams(search);
  for (const name of Object.keys(fields)) {
    const field: any = fields[name];
    const all = given.getAll(name);
    // (Not `??`: a field's value may be null.)
    const value: any = all.length === 0 ? undefined : field.read(all);
    found[name] = value === undefined ? field.usual : value;
  }
  return found;
}

/** In the order of the route's fields, so that one place has one address; without what is as usual. */
export function writeQuery(fields: any, values: any): string {
  const out = new URLSearchParams();
  for (const name of Object.keys(fields)) {
    // (Its own alone: in a page every object has a `constructor`, which nobody gave.)
    const value: any = Object.hasOwn(values, name) ? values[name] : undefined;
    if (value === undefined) {
      continue;
    }
    const field: any = fields[name];
    const [said, usual]: [string[], string[]] = [
      field.write(value) as string[],
      field.write(field.usual) as string[],
    ];
    if (said.length === usual.length && said.every((x, i) => x === usual[i])) {
      continue;
    }
    for (const x of said) {
      out.append(name, x);
    }
  }
  return out.toString();
}
