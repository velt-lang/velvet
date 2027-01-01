// router (internal): the fields of a route's query, for a page: the half of `#fields` that a page's script has. It keeps the app's own object.
// (A server's half: fields.velt.)

/** What a route has of its query's fields: it reads an address's query and writes a link's. */
export class Fields {
  readonly #of: any;

  /** `of`: the app's object of fields, `{ q: text(), page: number(1) }`. */
  constructor(of: any) {
    this.#of = of;
  }

  /** All values, each the usual one where the address has none or one that can't be read. `search`: without its "?". */
  read(search: string): Record<string, any> {
    const found: Record<string, any> = {};
    const given = new URLSearchParams(search);
    for (const name of Object.keys(this.#of)) {
      const field: any = this.#of[name];
      const all = given.getAll(name);
      // (Not `??`: a field's value may be null.)
      const value: any = all.length === 0 ? undefined : field.read(all);
      found[name] = value === undefined ? field.usual : value;
    }
    return found;
  }

  /** In the order of the route's fields, so that one place has one address; without what is as usual. */
  write(values: any): string {
    const out = new URLSearchParams();
    for (const name of Object.keys(this.#of)) {
      // (Its own alone: in a page every object has a `constructor`, which nobody gave.)
      const value: any = Object.hasOwn(values, name) ? values[name] : undefined;
      if (value === undefined) {
        continue;
      }
      const field: any = this.#of[name];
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
}
