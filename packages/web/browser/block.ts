// Blocks: the same JSX place gives the same template, so only the values of its holes can differ. A render's result is compared
// value by value, never node by node.

import { Handler } from "./handler";
import { Part, type Key, type N } from "velvet/core/page/part";
import { edge, textOf, TextPart } from "./text";
import { part, patched } from "./place-part";
import { Cursor, differs } from "./cursor";
import { make, put, shape, type Shape } from "./nodes";
import { isAttr, setAttr } from "./place";

/** An element of a template: tag ("" for a fragment), fixed attributes, holes in attributes, children. */
type Spec = [tag: string, fixed: Record<string, string>, live: [name: string, hole: number][], children: (string | number | Spec)[]];

const TEXT = 1, ATTR = 2, HANDLER = 3, SPREAD = 6;
/** The kinds that are bound to their element once, and given each later value: a `model` is 4, a `ref` 8, `open` of a modal dialog 12, and no other kind is a multiple of it. */
const BOUND = 4;
/** What does the holes of one kind: to an element, the value of now and that of the last render. A bound one is told instead whether the element was there. */
type Does = (el: any, now: any, was: any, found?: boolean) => any;

class Template {
  readonly still: Block;
  private made: Shape | null = null;
  /** For each hole, the way to its node (its element, or the text that stands for it). */
  private ways: number[][] = [];
  /** For a hole without a text to stand for it: how many nodes are before it in its parent. */
  private before: number[] = [];
  readonly names: string[] = [];
  /** `more`: what does the kinds above 3 that it has. */
  constructor(readonly spec: Spec, readonly kinds: number[], readonly more: Record<number, Does> = {}) {
    this.still = new Block(this, [], undefined);
    this.name(spec);
  }

  private name([, , live, children]: Spec): void {
    for (const [name, hole] of live) this.names[hole] = name;
    for (const c of children) if (typeof c === "object") this.name(c);
  }

  /**
   * New nodes, and for each hole its element, the text that stands for it, or (`next` not
   * `undefined`) its parent and the node it comes before.
   */
  make(parent: N, values: unknown[]): { root: N; at: N[]; next: (N | null | undefined)[] } {
    this.made ??= this.shape(this.spec, [], values);
    const root = make(this.made, parent), next: (N | null | undefined)[] = [];
    const at = this.ways.map((way) => { let n = root; for (const i of way) n = child_(n, i)!; return n; });
    for (let i = 0; i < at.length; i++) next.push(this.before[i] === undefined ? undefined : child_(at[i], this.before[i]));
    return { root, at, next };
  }

  // A hole that holds a text in the first block made gets a text in the shape; one that holds
  // elements gets none.
  private shape([tag, fixed, live, children]: Spec, way: number[], values: unknown[]): Shape {
    const inner: (Shape | string)[] = [];
    for (const [, hole] of live) this.ways[hole] = way;
    for (const c of children) {
      if (typeof c === "number" && typeof values[c] === "object" && values[c] !== null) {
        this.ways[c] = way;
        this.before[c] = inner.length;
        continue;
      }
      if (typeof c === "number") this.ways[c] = [...way, inner.length];
      inner.push(typeof c === "object" ? this.shape(c, [...way, inner.length], values) : typeof c === "string" ? c : "");
    }
    return shape(tag, fixed, inner);
  }
}

function child_(parent: N, i: number): N | null {
  let n = parent.firstChild;
  while (i-- > 0) n = n.nextSibling;
  return n;
}

/** What JSX of elements gives: which template, and the values of its holes. */
export class Block {
  constructor(readonly t: Template, readonly values: unknown[], readonly key: Key) {}
}
export const template = (spec: Spec, kinds: number[], more?: Record<number, Does>): Template => new Template(spec, kinds, more);
export const block = (t: Template, values: unknown[], key?: Key): Block => new Block(t, values, key);

/** Whether an element that was there has another attribute than the app gives it. */
function wrong(el: HTMLElement, name: string, value: unknown): boolean {
  if (isAttr(el, name, value)) return false;
  differs(el, `${name}=${value}`);
  return true;
}

/**
 * What stands in the place of hole `c` now, when it is a stranger's element: found as a takeover finds its way, child by child of what the app put there,
 * from `n` on. (A stranger that puts one node for one keeps the count. `holes`: the block's.) A translator's is known by its tag, and when the page is translated
 * back by a text with the letters that were written there last (`was`); anything else is taken for the app's own, which stands there when the text was
 * taken out and nothing put.
 */
function lost(holes: readonly unknown[], children: Spec[3], n: N, c: number, was: string): N {
  for (const k of children) {
    // (Nothing is there: then nobody knows where. So it ends too when the block's own first node is the one that is gone.)
    if (!n) break;
    if (k === c) {
      if (n.localName === "font" || n.data === was) return n;
      break;
    }
    // An element of the app is looked into; a hole before this one is passed by its last node, if that still stands in the page; a text is one node.
    const p: Part | N = typeof k === "object" ? lost(holes, k[3], n.firstChild, c, was) : typeof k === "number" && holes[k];
    if (p?.nodeType) return p;
    n = (p?.last?.parentNode ? p.last : n).nextSibling;
  }
}

export class BlockPart extends Part {
  private t: Template;
  private values: unknown[];
  /** For each hole: its part, its handler, or its element. */
  private holes: any[];
  private one: N | null = null;
  private edges: [Part | N, Part | N] | null = null;

  constructor(b: Block, at: Cursor) {
    super();
    this.t = b.t;
    this.key = b.key;
    this.values = b.values;
    this.holes = new Array(b.values.length);
    if (at.hydrate) this.take(b.t.spec, at, true);
    else this.make(at);
  }

  get first(): N {
    return this.one ?? edge(this.edges![0], true);
  }
  get last(): N {
    return this.one ?? edge(this.edges![1], false);
  }

  private make(at: Cursor): void {
    const { values, holes, t } = this, { parent } = at;
    const { root, at: nodes, next } = t.make(parent, values);
    const whole = t.spec[0] !== "";
    // The edges of several nodes, before they are taken out of what holds them.
    const from = whole ? null : root.firstChild;
    let to = from;
    if (!whole) for (let n = from; n !== null; n = n.nextSibling) to = n;
    let inner = false;
    for (let i = 0; i < nodes.length; i++) {
      const v = values[i], node = nodes[i];
      if (t.kinds[i] > TEXT) this.attr(i, node, false);
      else if (typeof v !== "object" || v === null) {
        const s = textOf(v);
        if (next[i] === undefined) {
          if (s !== "") node.data = s;
          holes[i] = new TextPart(node, v);
        } else {
          const text = new Text(s);
          put(node, text, next[i]!);
          holes[i] = new TextPart(text, v);
        }
      } else inner = true;
    }
    // First into its place, then what is inside it: a tree that is put in whole is walked again at
    // every level above it.
    at.put(root);
    if (inner) {
      for (let i = 0; i < nodes.length; i++) {
        const v = values[i], node = nodes[i], before = next[i];
        if (holes[i] !== undefined || t.kinds[i] > TEXT) continue;
        // What stood beside others without a tag around them stands in `parent` now.
        if (before !== undefined) {
          const beside = node === root && !whole;
          holes[i] = part(v, new Cursor(beside ? parent : node, before ?? (beside ? at.next : null), false));
        } else {
          const own = node.parentNode;
          holes[i] = part(v, new Cursor(own, node, false));
          node.remove();
        }
      }
    }
    if (whole) this.one = root;
    else {
      const kids = t.spec[3], a = kids[0], b = kids[kids.length - 1];
      this.edges = [typeof a === "number" ? holes[a] : from!, typeof b === "number" ? holes[b] : to!];
    }
  }

  /** The nodes that are there, in the order the server wrote them. */
  private take([tag, fixed, live, children]: Spec, at: Cursor, top: boolean): N {
    let inner = at, el: N = null;
    if (tag !== "") {
      const got = at.element(tag);
      el = got.el;
      if (top) this.one = el;
      for (const name in fixed) if (!got.found || wrong(el, name, fixed[name])) setAttr(el, name, fixed[name]);
      inner = new Cursor(el, got.found ? el.firstChild : null, got.found);
      for (const [, hole] of live) this.attr(hole, el, got.found);
    }
    let from: Part | N = null, to: Part | N = null;
    for (const c of children) {
      if (typeof c === "object") to = this.take(c, inner, false);
      else if (typeof c === "string") to = inner.text(c);
      else to = this.holes[c] = part(this.values[c], inner);
      from ??= to;
    }
    if (tag === "") this.edges = [from, to];
    // (What is in an element that is empty in the app is somebody else's, or the text that was typed.)
    else if (children.length > 0) inner.rest(null);
    return el;
  }

  private attr(i: number, el: N, found: boolean): void {
    const v = this.values[i], kind = this.t.kinds[i];
    if (kind === HANDLER) el.addEventListener(this.t.names[i].slice(2).toLowerCase(), (this.holes[i] = new Handler(v as any)));
    else if (kind % BOUND === 0) this.holes[i] = this.t.more[kind](el, v, found);
    else {
      this.holes[i] = el;
      if (found && kind === SPREAD) this.t.more[kind](el, v, undefined, true);
      else if (found ? kind === ATTR && wrong(el, this.t.names[i], v) : v != null && (v !== false || kind === ATTR)) this.set(i, v, undefined);
    }
  }

  private set(i: number, now: unknown, was: unknown): void {
    const { kinds, names, more } = this.t, does = more[kinds[i]];
    if (does) does(this.holes[i], now, was);
    else setAttr(this.holes[i], names[i], now);
  }

  patch(v: unknown): boolean {
    if (!(v instanceof Block) || v.t !== this.t || v.key !== this.key) return false;
    const old = this.values, now = v.values, { kinds } = this.t;
    if (old === now) return true;
    this.values = now;
    for (let i = 0; i < now.length; i++) {
      const v = now[i];
      if (v === old[i]) continue;
      const kind = kinds[i];
      if (kind <= TEXT) {
        const hole = this.holes[i];
        // A text that is written and no longer stands in the page: a browser's translator takes each text out and puts its own element in its place.
        if (hole.node?.parentNode === null) lost(this.holes, this.t.spec[3], this.one?.firstChild ?? this.first, i, hole.node.data)?.replaceWith(hole.node);
        this.holes[i] = patched(hole, v);
      }
      else if (kind === HANDLER) this.holes[i].f = v;
      else if (kind % BOUND === 0) this.holes[i].give(v);
      else this.set(i, v, old[i]);
    }
    return true;
  }

  end(): void {
    const { kinds } = this.t;
    // (What JSX shows, and what is bound to an element: 0, 4, 8 and 12.)
    for (let i = 0; i < kinds.length; i++) if (kinds[i] % BOUND === 0) this.holes[i].end();
  }
}
