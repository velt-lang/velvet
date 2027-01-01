// `errorScope` of a context, and its place: what is in it, or the fallback; and what the server wrote for either.

import type { Context } from "./cx";
import { owned, Owner, owner } from "./owner";
import { Child, child, Part, removeNodes, type N, type R } from "./part";
import { part, patched } from "./place-part";
import { Cursor, shape } from "./renderer";
import { onError } from "./scopes";
import { gone, late } from "./sent";
import { build } from "./signal";

interface ErrorScope {
  fallback?: (error: Error, retry: () => void) => unknown;
  onError?: (error: Error) => void;
}

export class ErrorPart extends Part {
  private own: Owner;
  private inner!: Part;
  private failed = false;
  private r: R;
  private mark: string | null = null;

  constructor(private v: Child, at: Cursor) {
    super();
    this.r = at.r;
    this.key = v.key;
    this.own = new Owner(owner);
    this.inner = this.take(at);
  }

  /** Where something in it is late, the server put marks around it: the fallback may come there. */
  private take(at: Cursor): Part {
    const id = at.mark;
    if (id === null || !id.startsWith("e")) return this.place(at);
    const mark = at.skip(), { r } = at;
    this.mark = id;
    late.set(id, () => {
      this.inner.end();
      this.own.end();
      this.inner = build(() => this.place(new Cursor(r, r.parent(mark), r.next(mark), true)));
    });
    const made = this.place(at);
    if (at.mark === `/${id}`) at.skip();
    return made;
  }

  private place(at: Cursor): Part {
    const { r, parent } = at;
    this.failed = false;
    const own = (this.own = new Owner(this.own.outer));
    onError(own, (e) => this.fail(e));
    if (at.mark === "!") return this.takeFailed(at);
    const start = r.make("", parent), { next } = at;
    r.put(parent, start, next);
    try {
      return owned(own, () => part(this.v.props.children, at));
    } catch (e) {
      // Nothing of the half stays, nor of what the server wrote for it.
      own.end();
      if (at.hydrate) at.next = null;
      for (let n = r.next(start); n !== at.next; n = r.next(start)) r.remove(parent, n!);
      return this.fallback(e, new Cursor(r, parent, at.next, false));
    } finally {
      r.remove(parent, start);
    }
  }

  /** It failed on the server, which wrote the fallback between two marks: tried here beside the page. */
  private takeFailed(at: Cursor): Part {
    const { r, parent } = at, mark = at.skip(), aside = r.make(shape(""), parent);
    r.remove(parent, mark);
    let made: Part;
    let fits = false;
    try {
      made = owned(this.own, () => part(this.v.props.children, new Cursor(r, aside, null, false)));
      fits = true;
    } catch (e) {
      this.own.end();
      made = this.fallback(e, at);
    }
    while (at.next !== null) {
      const last = at.mark === "/!";
      r.remove(parent, at.skip());
      if (last) break;
    }
    if (fits) at.put(aside);
    return made;
  }

  private fallback(e: unknown, at: Cursor): Part {
    this.failed = true;
    const error = e instanceof Error ? e : new Error(String(e)), { onError: tell, fallback } = this.v.props as ErrorScope;
    try {
      tell?.(error);
    } catch (also) {
      reportError(also);
    }
    // What fails in the fallback is for the scope further out.
    const own = (this.own = new Owner(this.own.outer));
    return owned(own, () => part(fallback?.(error, () => this.retry()), at));
  }

  private swap(make: (at: Cursor) => Part): void {
    const old = this.inner, { r } = this, { first } = old;
    const at = new Cursor(r, r.parent(first), first, false);
    old.end();
    this.own.end();
    this.inner = build(() => make(at));
    removeNodes(old, r);
  }
  private fail(e: unknown): void {
    this.swap((at) => this.fallback(e, at));
  }
  /** After what else the handler changed has reached the page. */
  private retry(): void {
    const { own } = this;
    queueMicrotask(() => { if (this.failed && this.own === own) this.swap((at) => this.place(at)); });
  }

  get first(): N {
    return this.inner.first;
  }
  get last(): N {
    return this.inner.last;
  }
  patch(v: unknown): boolean {
    if (!(v instanceof Child) || v.c !== this.v.c || v.key !== this.key) return false;
    this.v = v;
    if (!this.failed) {
      try {
        const now = owned(this.own, () => patched(this.inner, v.props.children, this.r));
        // A component below that failed has put the fallback here already.
        if (!this.failed) this.inner = now;
      } catch (e) {
        this.fail(e);
      }
    }
    return true;
  }
  end(): void {
    gone(this.mark);
    this.inner.end();
    this.own.end();
  }
}

// (Both written out, not made by a call: what calls something at the start of a script stays in it, used or not.)
const Scoped = { part: ErrorPart };
/** What the component shows is a component by itself: it is made again alone when it fails. */
const Shown = { setup: ({ props }: Context) => () => props.render() };

declare module "./cx" {
  interface Context {
    readonly errorScope: (options: ErrorScope) => void;
  }
}
export const errorScope = (cx: Context) => ({ fallback, onError }: ErrorScope): void => {
  cx.around = (render) => {
    const children = child(Shown, { render });
    return () => child(Scoped, { fallback, onError, children });
  };
};
