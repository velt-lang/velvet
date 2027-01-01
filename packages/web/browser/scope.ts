// `errorScope` of a context: what a component shows stands in a part that catches what fails in it. (The part itself is a page's: errors.ts.)

import type { Context } from "./cx";
import { child } from "./part";

export interface ErrorScope {
  fallback?: (error: Error, retry: () => void) => unknown;
  onError?: (error: Error) => void;
}

/** What JSX of a scope gives: `part` is the page's part for it, which `start` puts here (lib.ts). */
export const Scoped: { part?: unknown } = {};
/** What the component shows is a component by itself: it is made again alone when it fails. */
const Shown = { setup: ({ props }: Context) => () => props.render() };
export const errorScope = (cx: Context) => ({ fallback, onError }: ErrorScope): void => {
  cx.around = (render) => {
    const children = child(Shown, { render });
    return () => child(Scoped, { fallback, onError, children });
  };
};
