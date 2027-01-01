// A value seen another way, for inputs: `model={trimmed(name)}`. (The same words and rules as packages/core/src/model.velt.)

export interface Model<T> {
  value: T;
  peek(): T;
}

/** `get` for the input, `set` for the signal. */
export function view<A, B>(of: Model<A>, get: (a: A) => B, set: (b: B, old: A) => A): Model<B> {
  return {
    get value() {
      return get(of.value);
    },
    // Not followed: an effect that writes through a view doesn't run again for it.
    set value(b) {
      of.value = set(b, of.peek());
    },
    peek: () => get(of.peek()),
  };
}

export const trimmed = (of: Model<string>): Model<string> => view(of, (s) => s, (s) => s.trim());

const DECIMAL = /^[+-]?(\d+\.?\d*|\.\d+)(e[+-]?\d+)?$/i;

/** "12", "-0.5", "1e3" as a number, null for anything else: `Number` also takes "", "0x10" and "Infinity". */
export function decimal(text: string): number | null {
  const n = DECIMAL.test(text.trim()) ? Number(text) : NaN;
  return Number.isFinite(n) ? n : null;
}

/** A number typed as text; what is no number leaves the old one. */
export const numeric = (of: Model<number>): Model<string> => view(of, (n) => `${n}`, (s, old) => decimal(s) ?? old);

/** The same for a number that may be missing: an empty field is null. */
export const numberOrNull = (of: Model<number | null>): Model<string> =>
  view(of, (n) => (n === null ? "" : `${n}`), (s, old) => (s.trim() === "" ? null : decimal(s) ?? old));
