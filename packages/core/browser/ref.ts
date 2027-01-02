// A name for what a component gives with `expose`, or for a tag's element; `expose` of a context.

import type { Context } from "./cx";

/** What has the ref: null before there is one, and after it ended. */
export class Ref<T> {
  current: T | null = null;
}

/** `const box = ref<Rows>();` … `<List ref={box} />` … `box.current?.scrollTo(5)`. */
export const ref = <T>(): Ref<T> => new Ref();
export const expose = ({ props, own }: Context) => (api: any): void => {
  const to: Ref<any> | undefined = props.ref;
  if (to === undefined) return;
  to.current = api;
  own.onEnd(() => { if (to.current === api) to.current = null; });
};

type To = Ref<Element> | null | undefined;
/** A tag's `ref`: it has the element until that ends, or until a render gives another. Only a page with a `ref` on a tag has this in its script. */
export function elementRef(el: Element, to: To): { give(next: To): void; end(): void } {
  const give = (next: To): void => {
    if (to && to.current === el) to.current = null;
    if ((to = next)) to.current = el;
  };
  const end = (): void => give(null);
  give(to);
  return { give, end };
}
