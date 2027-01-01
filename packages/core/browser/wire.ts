// velvet/core/wire, a page's half: it has no types when it runs, so it reads an answer by the shape that came with it and writes by the value. The shape is explained in
// src/wire/shape_generate.velt. Both halves are held together by the same cases, tests/wire-cases.json.

export class WireError extends Error {
  readonly field: string;
  readonly says: string;

  constructor(field: string, says: string) {
    super(field === "" ? says : `\`${field}\`: ${says}`);
    this.field = field;
    this.says = says;
  }
}

type Shape = 0 | number | string | readonly [string, ...(Shape | string)[]];
type Dictionary = Record<string, unknown>;

/** What a server wrote with `writeShaped`. Its own answer, so it isn't doubted; one that isn't JSON (a sign-in page of a hotel's network) throws. */
export function readTrusted(text: string): unknown {
  let all: { v?: unknown; s?: Shape[] } | null;
  try {
    all = JSON.parse(text);
  } catch {
    all = null;
  }
  if (typeof all !== "object" || all === null || Array.isArray(all)) {
    throw new WireError("", "this is no answer of the app's server");
  }
  return taken(all);
}

/** The value in what `writeShaped` wrote, which is JSON no more: what stands in a page's script. It is changed where it is. */
export function taken(all: { v?: unknown; s?: unknown }): unknown {
  return all.s === undefined ? all.v : made(1, all.v, all.s as Shape[]);
}

function fits(shape: Shape, value: unknown): boolean {
  if (typeof shape === "string") {
    return typeof value === "string";
  }
  const word = (shape as [string])[0];
  return word === "|" || word === "u" || (Array.isArray(value) ? "asmt".includes(word) : typeof value === "object" && "or".includes(word));
}

/** `value` as its shape says; lists and objects are changed where they are, as `JSON.parse` made them for nobody else. */
function made(shape: Shape, value: unknown, parts: Shape[]): unknown {
  if (typeof shape === "number") {
    return shape === 0 ? value : made(parts[shape - 1], value, parts);
  }
  if (value === null) {
    return shape[0] === "u" ? undefined : null;
  }
  if (!fits(shape, value)) {
    return value;
  }
  if (shape === "d") {
    return new Date(value as string);
  }
  if (shape === "n") {
    return BigInt(value as string);
  }
  if (shape === "b") {
    return Uint8Array.from(atob(value as string), (c) => c.charCodeAt(0));
  }
  const [word, ...inner] = shape as [string, ...Shape[]];
  const all = value as unknown[];
  switch (word) {
    case "|": {
      const one = inner.find((s) => fits(s, value));
      return one === undefined ? value : made(one, value, parts);
    }
    case "u":
      return made(inner[0], value, parts);
    case "a":
      return all.map((x) => made(inner[0], x, parts));
    case "s":
      return new Set(all.map((x) => made(inner[0], x, parts)));
    case "m":
      return new Map((value as [unknown, unknown][]).map(([k, x]) => [made(inner[0], k, parts), made(inner[1], x, parts)]));
    case "t":
      return all.map((x, i) => made(inner[i], x, parts));
    // (Only what the object has of its own is set, so a name `__proto__`, which `JSON.parse` makes a name like any other, stays one.)
    case "r":
      for (const name of Object.keys(value as Dictionary)) {
        (value as Dictionary)[name] = made(inner[0], (value as Dictionary)[name], parts);
      }
      return value;
    default:
      for (let i = 0; i < inner.length; i += 2) {
        const name = inner[i] as string;
        if (Object.hasOwn(value as Dictionary, name)) {
          (value as Dictionary)[name] = made(inner[i + 1], (value as Dictionary)[name], parts);
        }
      }
      return value;
  }
}

/** For a server, which knows the type and wants no shape. Throws a `WireError` with the field's name for what can't be written. */
export function write(value: unknown): string {
  return value === undefined ? "{}" : `{"v":${text(value, "", 0)}}`;
}

/** The same limits as in src/wire/puts.velt. */
const DEEPEST = 100;
const MOST_DIGITS = 4000;

function text(value: unknown, at: string, depth: number): string {
  const no = (says: string): WireError => new WireError(at, says);
  switch (typeof value) {
    case "string":
    case "boolean":
      return JSON.stringify(value);
    case "number":
      if (!Number.isFinite(value)) {
        throw no(`${value} can't be written; say null, or leave it out`);
      }
      return JSON.stringify(value);
    case "bigint": {
      const digits = `${value}`;
      if (digits.replace("-", "").length > MOST_DIGITS) {
        throw no(`it has more than ${MOST_DIGITS} digits`);
      }
      return `"${digits}"`;
    }
    case "undefined":
      return "null";
    case "object":
      break;
    default:
      throw no(`a ${typeof value} can't travel`);
  }
  if (value === null) {
    return "null";
  }
  if (value instanceof Date) {
    if (Number.isNaN(value.getTime())) {
      throw no("this Date is no date");
    }
    return `"${value.toISOString()}"`;
  }
  if (value instanceof Uint8Array) {
    return `"${btoa(Array.from(value, (b) => String.fromCharCode(b)).join(""))}"`;
  }
  if (depth >= DEEPEST) {
    throw no(`more than ${DEEPEST} lists and objects are in each other here`);
  }
  // (`by` 2: a Map's pair is a list as well.)
  const inside = (name: string | number, x: unknown, by = 1): string => text(x, at === "" ? `${name}` : `${at}.${name}`, depth + by);
  if (value instanceof Map) {
    return `[${[...value].map(([k, x], i) => `[${inside(i, k, 2)},${inside(i, x, 2)}]`).join()}]`;
  }
  if (Array.isArray(value) || value instanceof Set) {
    // (`from`: a hole in a list is `undefined`.)
    return `[${Array.from(value as unknown[], (x, i) => inside(i, x)).join()}]`;
  }
  const kind = Object.getPrototypeOf(value);
  if (kind !== Object.prototype && kind !== null) {
    throw no(`\`${kind.constructor?.name}\` is a class, and only what it holds could travel: give an object with what is needed of it`);
  }
  const fields = Object.entries(value).filter(([, x]) => x !== undefined);
  return `{${fields.map(([name, x]) => `${JSON.stringify(name)}:${inside(name, x)}`).join()}}`;
}
