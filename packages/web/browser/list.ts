// A list: rows are matched by key, and as few of them move as can be.

import { Block } from "./block";
import { order } from "./order";
import { Child, Part, type Key, type N } from "velvet/core/page/part";
import { removeNodes, TextPart } from "./text";
import { part } from "./place-part";
import { Cursor } from "./cursor";
import { put } from "./nodes";

declare const __DEV__: boolean;

export class ListPart extends Part {
  private rows: Part[];
  constructor(private old: unknown[], at: Cursor) {
    super();
    const v = old;
    this.rows = v.map((x) => part(x, at));
    if (this.rows.length === 0) this.rows.push(new TextPart(at.text(""), null));
    check(v);
  }

  get first(): N {
    return this.rows[0].first;
  }
  get last(): N {
    return this.rows[this.rows.length - 1].last;
  }

  patch(v: unknown): boolean {
    if (v === this.old) return true;
    if (!Array.isArray(v)) return false;
    this.old = v;
    check(v);
    const old = this.rows;
    // The usual cases first: the same rows, more or fewer at the end.
    let same = 0;
    const both = Math.min(old.length, v.length);
    while (same < both && old[same].key === keyOf(v[same]) && old[same].patch(v[same])) same++;
    if (same === v.length && same === old.length) return true;
    const parent = old[0].first.parentNode, end = this.last.nextSibling;
    // And the same at the end.
    let tail = 0;
    while (tail < both - same && old[old.length - 1 - tail].key === keyOf(v[v.length - 1 - tail]) && old[old.length - 1 - tail].patch(v[v.length - 1 - tail])) tail++;
    const next = old.slice(0, same), was: number[] = [];
    const wanted = v.slice(same, v.length - tail), stop = old.length - tail;
    const used = new Uint8Array(old.length);
    let byKey: Map<Key, number> | null = null;
    for (let i = 0; i < wanted.length; i++) {
      const key = keyOf(wanted[i]);
      // Most rows are where they were.
      let at: number | undefined = same + i;
      if (at >= stop || old[at].key !== key) {
        if (byKey === null) {
          byKey = new Map();
          for (let k = same; k < stop; k++) if (old[k].key !== undefined && (k - same >= wanted.length || old[k].key !== keyOf(wanted[k - same]))) byKey.set(old[k].key, k);
        }
        at = byKey.get(key);
      }
      const row = at !== undefined && used[at] === 0 && old[at].patch(wanted[i]) ? old[at] : null;
      if (row !== null) used[at!] = 1;
      was.push(row === null ? -1 : at!);
      next.push(row ?? (null as any));
    }
    if (v.length === 0) {
      const only = end === null && parent.firstChild === this.first;
      for (const row of old) { row.end(); if (!only) removeNodes(row); }
      const empty = new Text();
      if (only) parent.textContent = "";
      put(parent, empty, end);
      next.push(new TextPart(empty, null));
    } else {
      const gone: Part[] = [];
      for (let i = same; i < stop; i++) if (used[i] === 0) gone.push(old[i]);
      for (const row of gone) row.end();
      const rows = next.slice(same);
      const seat = rows.map((r, i) => r ?? ({ first: null, last: null, i } as any));
      order(seat, was, parent, tail > 0 ? old[stop].first : end, (s: any, i, before) => {
        const made = part(wanted[i], new Cursor(parent, before, false));
        next[same + i] = made;
        s.first = made.first;
      });
      for (const row of gone) removeNodes(row);
      for (let i = stop; i < old.length; i++) next.push(old[i]);
    }
    this.rows = next;
    return true;
  }

  end(): void {
    for (const row of this.rows) row.end();
  }
}

/** In a development build: what stands between a component's tags. It comes as an array and is no list: each has its place in the source, and needs no key. */
const between = __DEV__ ? new WeakSet<unknown[]>() : null;
export function written(kids: unknown[]): unknown[] {
  if (__DEV__) between!.add(kids);
  return kids;
}

const keyOf = (v: unknown): Key => (v instanceof Child || v instanceof Block ? v.key : undefined);

function check(v: unknown[]): void {
  if (!__DEV__ || between!.has(v)) return;
  const seen = new Set<Key>();
  for (const x of v) {
    const key = keyOf(x);
    if (x instanceof Block || x instanceof Child) {
      if (key === undefined) return console.error(new Error("A list has rows without a key: a row that moves is made anew and loses its state. Write <Row key={…} …/>."));
      if (seen.has(key)) return console.error(new Error(`Two rows of a list have the key ${key}.`));
      seen.add(key);
    }
  }
}
