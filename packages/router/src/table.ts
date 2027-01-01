// router (internal): `Table`, which line of an app's table has an address. It is made when the program starts, never changes after, and one is
// enough for all requests.

import { DEV } from "velvet/core/target";
import type { Line, To } from "./entry";
import { readPath } from "./path";
import type { AnyRoute } from "./route";

/** So many lines "that were" may follow each other, and so many guards may send elsewhere: more are a ring. */
export const MOST: number = 10;

/** What an address leads to. */
export type Found = {
  /** As it was asked for. */
  readonly address: string;
  /** Null: nobody has the address, or it is another one now. */
  readonly page: Line | null;
  /** Null: nobody has it; `layouts` is then what stands around that all the same. */
  readonly route: AnyRoute | null;
  /** The outermost first. */
  readonly layouts: readonly Line[];
  readonly params: Record<string, string>;
  readonly search: string;
  readonly hash: string;
  /** The address that it is now, for good; "": it still is this one. */
  readonly to: string;
};

/** A line with a route of its own, and the layouts around it. A layout: what is missing in it. */
type Row = { readonly entry: Line; readonly route: AnyRoute; readonly layouts: readonly Line[] };

export class Table {
  /**
   * The first one that fits has the address. What is missing in a layout comes after all else, the longest paths first.
   * (Each that doesn't fit takes about 40 ns. From some thousand pages on, a list for each first part is worth its code.)
   */
  readonly #rows: readonly Row[];

  /** Throws for two lines with the same addresses, and for one outside of its layout's route. */
  constructor(entries: readonly Line[]) {
    const rows: Row[] = [];
    const missing: Row[] = [];
    take(entries, [], rows, missing);
    this.#rows = [
      ...rows.sort((a, b) => a.route.form.order < b.route.form.order ? -1 : 1),
      // (The one further in first: its path goes on from the other's, so it is the longer text.)
      ...missing.sort((a, b) => b.route.path.length - a.route.path.length),
    ];
  }

  /** By way of all that were. An address that is sent on and on is one that nobody has. */
  reach(address: string): Found {
    let found = this.find(address);
    for (let i: number = 0; found.to !== ""; i++) {
      found = this.find(i < MOST ? found.to : address, i === MOST);
    }
    return found;
  }

  /** `lost`: as if nobody had it, whoever has. */
  find(address: string, lost: boolean = false): Found {
    const read = readPath(address);
    const nobody: Found = {
      address,
      page: null,
      route: null,
      layouts: [],
      params: {},
      search: read?.search ?? "",
      hash: read?.hash ?? "",
      to: "",
    };
    if (read === null) {
      return nobody;
    }
    const { parts, search } = read;
    for (const { entry, route, layouts } of this.#rows) {
      const isLayout = entry.inside !== null;
      const params = lost && !isLayout ? null : route.form.read(parts, isLayout);
      if (params === null) {
        continue;
      }
      if (isLayout) {
        return { ...nobody, layouts, params };
      }
      const to = entry.to === null ? read.to : movedTo(entry.to, params, search);
      if (to === null) {
        return this.find(address, true);
      }
      const page = entry.to === null ? entry : null;
      return { ...nobody, page, route, layouts, params, to };
    }
    return nobody;
  }
}

function take(
  entries: readonly Line[],
  layouts: readonly Line[],
  rows: Row[],
  missing: Row[],
): void {
  for (const entry of entries) {
    const { route, inside } = entry;
    if (route !== null) {
      const { form, path } = route;
      const outer = layouts.find((l) => l.route !== null && !form.begins(l.route.form));
      if (outer !== undefined) {
        throw new Error(
          DEV
            ? `pages: "${path}" stands in the layout of "${outer.route?.path}", and doesn't begin as that does`
            : `pages: "${path}" 10`,
        );
      }
      if (inside === null) {
        const was = rows.find((r) => r.route.form.order === form.order);
        if (was !== undefined) {
          throw new Error(
            DEV
              ? `pages: "${was.route.path}" and "${path}" have the same addresses`
              : `pages: "${path}" 9`,
          );
        }
        rows.push({ entry, route, layouts });
      }
    }
    if (inside !== null) {
      const around = [...layouts, entry];
      if (route !== null && entry.options?.missing !== undefined) {
        missing.push({ entry, route, layouts: around });
      }
      take(inside, around, rows, missing);
    }
  }
}

/** Null: what the old address says can be no param of the new one. Somebody wrote it by hand, so nobody has it. */
function movedTo(line: To, params: Record<string, string>, search: string): string | null {
  try {
    return line(params, search);
  } catch (e) {
    if (e instanceof RangeError) {
      return null;
    }
    throw e;
  }
}
