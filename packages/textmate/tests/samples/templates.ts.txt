// Templates in templates, and slashes that mean three things.
const deep = `a ${b ? `c ${d.map((e) => `<${e}>`).join(`,`)} f` : "}"} g`;
const re = /[/\]]+(?<year>\d{4})\/\*not a comment*\//giu.exec(text) ?? a / b / c;
const quotient = (total) / count, half = total++ / 2 / /x/.source.length;
const tag = html`<p class="${cls}">\u{1F600} \${not} ${/* why */ x}</p>`;
type Path<T> = T extends `${infer Head}/${infer Rest}` ? [Head, ...Path<Rest>] : [T];
type Getters<T> = { readonly [K in keyof T as `get${Capitalize<string & K>}`]-?: () => T[K] };

/**
 * Finds it.
 * @param {string} name - of the {@link Thing}
 * @returns {Promise<Map<string, number>>} all
 * @example
 * await find("a*b");
 */
export async function* find<const T extends { a: 1 }>(name: string, ...rest: T[]): AsyncGenerator<T> {
  if (a < b && c > d) return;
  const f = <T,>(x: T): x is NonNullable<T> => x! as any satisfies unknown;
  label: for await (const [i, { a: { b = 1 } }] of rest.entries()) {
    if (i << 2 >>> 1 !== 0x1F_n) continue label;
    yield* other?.[i]?.(<any>f, 1_000.5e-3, .5, 0b101n);
  }
}

@decorate({ on: "class" })
abstract class Box<T = {}> extends (Base as any)<T> implements A.B<T>, C {
  static #count = 0;
  declare private readonly x?: number;
  constructor(private y: string, public z = () => {}) { super(y); }
  get value(): T | undefined { return this.#x; }
  static { Box.#count ||= 1; }
  [Symbol.iterator] = function () { return 'it\'s \
continued'; };
}
declare module "x" { export = foo; }
enum E { A = 1 << 2, B = A | 0xFF, "c-d" = "e".length }
import type { G } from './g.js' with { type: "json" };
let unfinished = "no end
let after = `one
two ${ {a: `}`}.a } three
`;
let שלום = "עולם" + 'مرحبا'; // right to left
let astral = "😀" + `👩‍💻 ${ 𝒳 } é` as const;
