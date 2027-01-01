// What a component's JSX gives, what is shown of it, and what a page gives to the files that know no element. (The core's: nothing here is the DOM's.)

/** A node of the target: the core never looks into one. */
export type N = any;
export type Key = string | number | undefined;

/** Something that is shown: it has at least one node. */
export abstract class Part {
  key: Key = undefined;
  abstract get first(): N;
  abstract get last(): N;
  /** Takes over `v` if it is the same kind of thing; false: put another in its place. */
  abstract patch(v: unknown): boolean;
  /** Ends what is alive in it; its nodes are the caller's. */
  abstract end(): void;
}

/** Where the next thing is put, or where what a server wrote is found. (A page's `Cursor`; the core uses no more of it than this.) */
export interface Place {
  readonly parent: N;
  readonly mark: string | null;
  skip(): N;
  put(node: N): N;
}

/** Something shown that puts itself into its place. */
export abstract class Self {
  abstract place(at: Place): Part;
}

/** What JSX of a component gives. */
export class Child {
  constructor(readonly c: (props: any) => any, readonly props: Record<string, unknown>, readonly key: Key) {}
}

export const child = (c: any, props: Record<string, unknown>, key?: Key): Child => new Child(c, props, key);

/**
 * What a page gives to the core, as a target's `Out` does on a server: the core names no file that makes or finds elements. `start` fills it (lib.ts).
 * `part`, `patched`: put what a render gave into its place, or change what is there. `beside`: a place that isn't on the page yet (its `parent` is moved
 * in later). `seen`: `f` when the page is hidden, or shown again.
 */
export interface Target {
  /** What shows `v`: `was` itself when it can take the new value, else a new part in its place; at `at` where nothing was. */
  shown(was: Part | null, v: unknown, at: Place): Part;
  beside(): Place;
  seen(own: unknown, hidden: boolean, f: () => unknown): void;
  /** Whether the server's answer is still on its way. */
  loading(): boolean;
  /** From now on `ended` runs when the answer has ended. Gives what takes a late part's template away, once it has done its work. */
  heard(ended: () => void): (id: string | number) => void;
}
export const target = {} as Target;
