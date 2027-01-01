// A component in the page: its setup once, its render function whenever something it read has changed.

import { Context } from "./cx";
import { owned, Owner, owner } from "./owner";
import { Child, Part, type N, type R } from "./part";
import { part, patched } from "./place-part";
import { bound, fieldsOf, Props, propsClass, type PropsClass } from "./props";
import type { Cursor } from "./renderer";
import { guarded } from "./scopes";
import { build, Effect, tell, unread } from "./signal";

/** A component in the page: made by `component` (setup and render function) or a plain function. */
export class ChildPart extends Part {
  private c: any;
  private props: Props;
  private inner: Part | null = null;
  private effect: Effect;
  private own: Owner;
  private r: R;

  constructor(v: Child, private at: Cursor) {
    super();
    this.r = at.r;
    const c = (this.c = v.c as any);
    this.key = v.key;
    const Class: PropsClass = (c.props ??= propsClass());
    const given = bound(c, v.props);
    fieldsOf(Class, given);
    const props = (this.props = new Class(given));
    const setup = c.setup as ((cx: Context) => () => unknown) | undefined;
    // One without a setup has no life of its own, but its turn is after its parent's.
    const own = (this.own = new Owner(owner));
    if (setup === undefined) {
      this.effect = new Effect(guarded(own, () => {
        const v = c(props);
        build(() => owned(own, () => this.show(v)));
      }), own.depth, true, (e) => this.made(e));
      return;
    }
    const cx = new Context(props, own);
    const render = build(() => owned(own, () => setup(cx)));
    unread(() => { for (const f of cx.created) f(); });
    const more = cx.halves?.(at);
    let first = true;
    const show = cx.around?.(render) ?? render;
    this.effect = new Effect(guarded(own, () => {
      const v = show();
      build(() => owned(own, () => this.show(v)));
      if (!first) unread(() => { for (const f of cx.updated) f(); });
      first = false;
    }), own.depth, true, (e) => this.made(e));
    more?.((at) => {
      this.inner!.end();
      this.inner = null;
      this.at = at;
      first = true;
      this.effect.go();
    });
  }

  /** The owner ends it too: what is half made when something fails has no part that would. */
  private made(e: Effect): void {
    this.props.$render = e;
    this.own.onEffectEnd(() => e.end());
  }

  private show(v: unknown): void {
    this.inner = this.inner === null ? part(v, this.at) : patched(this.inner, v, this.r);
  }

  get first(): N {
    return this.inner!.first;
  }
  get last(): N {
    return this.inner!.last;
  }

  patch(v: unknown): boolean {
    if (!(v instanceof Child) || v.c !== this.c || v.key !== this.key) return false;
    const { props } = this, old = props.$now, now = bound(this.c, v.props, old);
    let same = true;
    // A new function in an `on…` prop is there for who calls it, and no reason to render.
    for (const name in now) if (now[name] !== old[name] && !(ON.test(name) && typeof now[name] === "function" && typeof old[name] === "function")) same = false;
    for (const name in old) if (!(name in now)) same = false;
    fieldsOf(this.c.props, now);
    props.$now = now;
    if (same) return true;
    tell(props.$readers);
    this.effect.stale(DIRTY);
    return true;
  }

  end(): void {
    this.own.end();
    this.inner!.end();
  }
}
const ON = /^on[A-Z]/, DIRTY = 2;
