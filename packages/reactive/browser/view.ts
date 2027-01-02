// A value seen another way, for inputs: `model={trimmed(name)}`. (The same words and rules as packages/core/src/model.velt.)

export interface Model<T> {
  value: T;
  peek(): T;
}

/** What says when a field is to write what was typed into its model: nothing or 0 at each key, `WHEN_LEFT` when it is left, else so many ms after the last key. */
export interface Later {
  wait?: number;
}
export const WHEN_LEFT = -1;

/** A view of one that writes later writes later too. */
function seen<A, B>(of: Model<A> & Later, get: (a: A) => B, set: (b: B, old: A) => A, wait: number | undefined = of.wait): Model<B> & Later & { wasAt(): void } {
  return {
    get value() {
      return get(of.value);
    },
    // Not followed: an effect that writes through a view doesn't run again for it.
    set value(b) {
      of.value = set(b, of.peek());
    },
    peek: () => get(of.peek()),
    wait,
    // (A form's model is told through its views that somebody was at the field before the script came: model.ts.)
    wasAt: () => (of as { wasAt?(): void }).wasAt?.(),
  };
}

/** `get` for the input, `set` for the signal. */
export const view = <A, B>(of: Model<A>, get: (a: A) => B, set: (b: B, old: A) => A): Model<B> => seen(of, get, set);

const same = <T>(x: T): T => x;
/** What is typed reaches the value when the field is left, or at Enter, not at each key. */
export const whenLeft = <T>(of: Model<T>): Model<T> => seen(of, same, same, WHEN_LEFT);
/** What is typed reaches the value `ms` after the last key, and at once when the field is left. 0 is at each key; what is no time throws. */
export const debounce = <T>(of: Model<T>, ms: number): Model<T> => {
  if (!(ms >= 0) || ms === Infinity) throw new Error(`debounce: ${ms} is no time to wait; whenLeft waits until the field is left`);
  return seen(of, same, same, ms);
};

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
