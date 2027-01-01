// Objects whose fields are followed: `const s = state({ user: { name: "" }, rows: [] })`, read and
// changed as plain objects and arrays, in place. Who reads a field hears of that field alone.

import { noted, tell, track, unread, type Readers } from "./signal";

const made = new WeakMap<object, object>();
/** Of a followed object, the object itself. */
const RAW = Symbol("raw");
/** Read by whoever looks at which keys there are: `for…of`, `map`, `Object.keys`. */
const KEYS = Symbol("keys");
/** These change an array: what they read on the way is not what the caller reads. */
const changing = new Set(["push", "pop", "shift", "unshift", "splice", "sort", "reverse", "fill", "copyWithin"]);

const plain = (v: unknown): v is object => {
  if (typeof v !== "object" || v === null) return false;
  const p = Object.getPrototypeOf(v);
  return p === Object.prototype || p === null || Array.isArray(v);
};

const followable = (v: unknown): v is object => plain(v) || v instanceof Map || v instanceof Set;
const followed = (v: unknown): any => (followable(v) ? state(v) : v);

export function state<T extends object>(it: T): T {
  if (!followable(it) || (it as any)[RAW] !== undefined) return it;
  let p = made.get(it);
  if (p === undefined) made.set(it, (p = new Proxy(it, it instanceof Map || it instanceof Set ? new FollowedKeys() : new Followed())));
  return p as T;
}

export const raw = <T>(v: T): T => (typeof v === "object" && v !== null ? ((v as any)[RAW] ?? v) : v);

/** Notes who reads `key`. */
function heard(readers: Map<unknown, Readers | null>, key: unknown): void {
  const had = readers.get(key) ?? null, now = track(had);
  if (now !== had) readers.set(key, now);
}

class Followed implements ProxyHandler<any> {
  private readers = new Map<unknown, Readers | null>();

  get(it: any, key: PropertyKey, self: any): unknown {
    if (key === RAW) return it;
    const v = Reflect.get(it, key, self);
    if (typeof v === "function") {
      if (Array.isArray(it) && changing.has(key as string)) return (...args: unknown[]) => unread(() => v.apply(self, args));
      return v;
    }
    if (typeof key === "symbol") return v;
    heard(this.readers, key);
    noted(() => ({ get value() { return self[key]; }, set value(v) { self[key] = v; } }));
    return followed(v);
  }

  set(it: any, key: PropertyKey, v: unknown): boolean {
    v = raw(v);
    const had = Object.hasOwn(it, key), old = it[key], length = it.length;
    it[key] = v;
    if (!had || !Object.is(old, v)) tell(this.readers.get(key) ?? null);
    if (!had) tell(this.readers.get(KEYS) ?? null);
    // A longer or shorter array: `length` is read by all that walk it.
    if (Array.isArray(it) && key !== "length" && it.length !== length) tell(this.readers.get("length") ?? null);
    if (Array.isArray(it) && key === "length" && (v as number) < length) for (const [k, r] of this.readers) if (typeof k === "string" && Number(k) >= (v as number)) tell(r);
    return true;
  }

  deleteProperty(it: any, key: PropertyKey): boolean {
    const had = Object.hasOwn(it, key);
    delete it[key];
    if (had) {
      tell(this.readers.get(key) ?? null);
      tell(this.readers.get(KEYS) ?? null);
    }
    return true;
  }

  has(it: any, key: PropertyKey): boolean {
    if (typeof key === "string") heard(this.readers, key);
    return key in it;
  }

  ownKeys(it: any): (string | symbol)[] {
    heard(this.readers, KEYS);
    return Reflect.ownKeys(it);
  }
}

/** A Map or a Set: who asks for one key hears of that one, who walks it or asks its size of all. */
class FollowedKeys implements ProxyHandler<any> {
  private readers = new Map<unknown, Readers | null>();
  private told(...keys: unknown[]): void {
    for (const k of keys) tell(this.readers.get(k) ?? null);
  }

  get(it: Map<any, any> & Set<any>, name: PropertyKey): any {
    switch (name) {
      case RAW: return it;
      case "size": heard(this.readers, KEYS); return it.size;
      case "has": return (k: unknown) => { heard(this.readers, raw(k)); return it.has(raw(k)); };
      case "get": return (k: unknown) => { heard(this.readers, raw(k)); return followed(it.get(raw(k))); };
      case "set": return (k: unknown, v: unknown) => {
        const key = raw(k), now = raw(v), had = it.has(key);
        if (!had || !Object.is(it.get(key), now)) { it.set(key, now); this.told(key, KEYS); }
        return state(it);
      };
      case "add": return (k: unknown) => {
        const key = raw(k);
        if (!it.has(key)) { it.add(key); this.told(key, KEYS); }
        return state(it);
      };
      case "delete": return (k: unknown) => {
        const had = it.delete(raw(k));
        if (had) this.told(raw(k), KEYS);
        return had;
      };
      case "clear": return () => { for (const k of [...it.keys()]) this.get(it, "delete")(k); };
      case "forEach": return (f: (v: unknown, k: unknown, all: unknown) => void) => { for (const [k, v] of this.get(it, "entries")()) f(v, k, state(it)); };
      default: {
        const v = Reflect.get(it, name, it);
        if (typeof v !== "function") return v;
        return (...args: unknown[]) => {
          heard(this.readers, KEYS);
          const all = v.apply(it, args);
          // `keys`, `values`, `entries`, `for (… of …)`; what else there is gives no iterator: `isSubsetOf`, `union`.
          // (A Map's own iterator is its `entries`, a Set's its `values`. Only what `entries` gives is a pair, and no value of the app's.)
          return typeof all?.next !== "function" ? all : all.map((x: unknown) => (v === it.entries ? (x as unknown[]).map(followed) : followed(x)));
        };
      }
    }
  }
}
