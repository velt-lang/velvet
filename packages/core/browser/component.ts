// A component in the page: its setup once, its render function whenever something it read has changed.

import { Context } from "./cx";
import { owned, Owner, owner } from "velvet/reactive/page/owner";
import { Child, Part, target, type N, type Place } from "./part";
import { bound, fieldsOf, missed, Props, propsClass, type PropsClass } from "./props";
import { guarded } from "velvet/reactive/page/scopes";
import { build, Effect, tell, unread } from "velvet/reactive/page/signal";

declare const __DEV__: boolean;

/** A component in the page: made by `component` (setup and render function) or a plain function. */
export class ChildPart extends Part {
  private c: any;
  private props: Props;
  private inner: Part | null = null;
  private effect: Effect;
  private own: Owner;

  constructor(v: Child, private at: Place) {
    super();
    const c = (this.c = v.c as any);
    this.key = v.key;
    const Class: PropsClass = (c.props ??= propsClass());
    const given = bound(v.props);
    fieldsOf(Class, given);
    const props = (this.props = new Class(given));
    const own = (this.own = new Owner(owner));
    const cx = new Context(props, own);
    const render = build(() => owned(own, () => (c.setup ? c.setup(cx) : () => c(props)) as () => unknown));
    unread(() => { for (const f of cx.created) f(); });
    const more = cx.loads?.marks(at);
    let first = true;
    const show = cx.around?.(render) ?? render;
    this.effect = new Effect(guarded(own, () => {
      const v = show();
      build(() => owned(own, () => this.show(v)));
      if (!first) unread(() => { for (const f of cx.updated) f(); });
      first = false;
    }), own.depth, true, (e) => this.made(e));
    more?.();
  }

  /** The owner ends it too: what is half made when something fails has no part that would. */
  private made(e: Effect): void {
    this.props.$render = e;
    this.own.onEffectEnd(() => e.end());
  }

  private show(v: unknown): void {
    this.inner = target.shown(this.inner, v, this.at);
  }

  get first(): N {
    return this.inner!.first;
  }
  get last(): N {
    return this.inner!.last;
  }

  patch(v: unknown): boolean {
    if (!(v instanceof Child) || v.c !== this.c || v.key !== this.key) return false;
    const { props } = this, old = props.$now, now = bound(v.props, old);
    let same = true;
    // A new function in an `on…` prop is there for who calls it, and no reason to render.
    for (const name in now) if (now[name] !== old[name] && !(ON.test(name) && typeof now[name] === "function" && typeof old[name] === "function")) same = false;
    for (const name in old) if (!(name in now)) same = false;
    fieldsOf(this.c.props, now);
    props.$now = now;
    if (same) return true;
    if (__DEV__) missed(props, this.c.props, old);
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
