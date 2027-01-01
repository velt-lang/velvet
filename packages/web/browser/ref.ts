// A name for what a component gives with `expose`, and `expose` of a context.

import type { Context } from "./cx";

/** What has the ref: null before there is one, and after it ended. */
export class Ref<T> {
  current: T | null = null;
}

/** `const box = ref<Rows>();` … `<List ref={box} />` … `box.current?.scrollTo(5)`. */
export const ref = <T>(): Ref<T> => new Ref();

declare module "./cx" {
  interface Context {
    readonly expose: (api: any) => void;
  }
}
export const expose = ({ props, own }: Context) => (api: any): void => {
  const to: Ref<any> | undefined = props.ref;
  if (to === undefined) return;
  to.current = api;
  own.onEnd(() => { if (to.current === api) to.current = null; });
};
