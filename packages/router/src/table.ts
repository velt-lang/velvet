// router (internal): `Table`, which line of an app's table has an address. It is made when the program starts, never changes after, and one is
// enough for all requests.

import { DEV } from "velvet/core/target";
import { LayoutLine, Line, MovedLine, PageLine } from "./entry";
import { readPath } from "./path";
import type { Address } from "./path";
import type { AnyRoute } from "./route";

/** What an address leads to. "moved": to `to`, for good. "missing": nobody has it; `layouts` is then what stands around that all the same. */
export type Found = {
  readonly kind: "page" | "moved" | "missing";
  readonly page: PageLine | null;
  readonly route: AnyRoute | null;
  /** The outermost first. */
  readonly layouts: readonly LayoutLine[];
  readonly params: Record<string, string>;
  readonly search: string;
  readonly hash: string;
  readonly to: string;
};

/** A line with a route of its own, and the layouts around it. */
type Spot = {
  readonly entry: Line;
  readonly route: AnyRoute;
  readonly layouts: readonly LayoutLine[];
};

/** Where one is after some parts of a path: what may come next. */
class Node {
  readonly #fixed: Map<string, Node> = new Map<string, Node>();
  #one: Node | null = null;
  #rest: Spot | null = null;
  #here: Spot | null = null;

  /** Only while the table is made. */
  add(line: Spot, from: number): void {
    const { parts, path } = line.route.form;
    const part = from < parts.length ? parts[from] : null;
    const was = part === null ? this.#here : part.kind === "rest" ? this.#rest : null;
    if (was !== null) {
      throw new Error(
        `pages: "${was.route.path}" and "${path}" ${DEV ? "have the same addresses" : "12"}`,
      );
    }
    if (part === null) {
      this.#here = line;
    } else if (part.kind === "rest") {
      this.#rest = line;
    } else if (part.kind === "one") {
      const next = this.#one ?? new Node();
      this.#one = next;
      next.add(line, from + 1);
    } else {
      const next = this.#fixed.get(part.text) ?? new Node();
      this.#fixed.set(part.text, next);
      next.add(line, from + 1);
    }
  }

  /** A fixed part goes before a param, a param before the rest; where one leads nowhere the next is tried. */
  find(parts: readonly string[], from: number): Spot | null {
    if (from === parts.length) {
      return this.#here;
    }
    return this.#fixed.get(parts[from])?.find(parts, from + 1) ??
      this.#one?.find(parts, from + 1) ??
      this.#rest;
  }
}

export class Table {
  readonly #root: Node = new Node();
  /** The layouts that say what is missing in them, those with the longest paths first. */
  readonly #missing: readonly Spot[];

  /** Throws for two lines with the same addresses, and for one outside of its layout's route. */
  constructor(entries: readonly Line[]) {
    const missing: Spot[] = [];
    this.#take(entries, [], missing);
    this.#missing = missing.sort((a, b) => b.route.form.parts.length - a.route.form.parts.length);
  }

  #take(entries: readonly Line[], layouts: readonly LayoutLine[], missing: Spot[]): void {
    for (const entry of entries) {
      const { route } = entry;
      if (route !== null) {
        const outer = layouts.find((l) => l.route !== null && !route.form.begins(l.route.form));
        if (outer !== undefined) {
          throw new Error(
            DEV
              ? `pages: "${route.path}" stands in the layout of "${outer.route?.path}", and doesn't begin as that does`
              : `pages: "${route.path}" 13`,
          );
        }
      }
      if (entry instanceof LayoutLine) {
        const inside = [...layouts, entry];
        if (route !== null && entry.options?.missing !== undefined) {
          missing.push({ entry, route, layouts: inside });
        }
        this.#take(entry.inside, inside, missing);
      } else if (route !== null) {
        this.#root.add({ entry, route, layouts }, 0);
      }
    }
  }

  find(address: string): Found {
    const read = readPath(address);
    const line = read === null ? null : this.#root.find(read.parts, 0);
    if (read === null || line === null) {
      return this.#lost(read);
    }
    const { entry, route, layouts } = line;
    const params = route.form.beginning(read.parts);
    if (params === null) {
      return this.#lost(read);
    }
    const { path, bent, search, hash } = read;
    const found: Found = {
      kind: "page",
      page: entry instanceof PageLine ? entry : null,
      route,
      layouts,
      params,
      search,
      hash,
      to: "",
    };
    if (entry instanceof MovedLine) {
      const to = movedTo(entry, params, search);
      return to === null ? this.#lost(read) : { ...found, kind: "moved", to };
    }
    return bent
      ? { ...found, kind: "moved", to: `${path}${search === "" ? "" : `?${search}`}${hash}` }
      : found;
  }

  /** As if nobody had it, whoever has. */
  lost(address: string): Found {
    return this.#lost(readPath(address));
  }

  #lost(read: Address | null): Found {
    const nobody: Found = {
      kind: "missing",
      page: null,
      route: null,
      layouts: [],
      params: {},
      search: read?.search ?? "",
      hash: read?.hash ?? "",
      to: "",
    };
    if (read !== null) {
      for (const { route, layouts } of this.#missing) {
        const params = route.form.beginning(read.parts);
        if (params !== null) {
          return { ...nobody, layouts, params };
        }
      }
    }
    return nobody;
  }
}

/** Null: what the old address says can be no param of the new one. Somebody wrote it by hand, so nobody has it. */
function movedTo(entry: MovedLine, params: Record<string, string>, search: string): string | null {
  try {
    return entry.to(params, search);
  } catch (e) {
    if (e instanceof RangeError) {
      return null;
    }
    throw e;
  }
}
