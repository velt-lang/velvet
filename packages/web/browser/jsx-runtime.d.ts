// A page's tags, for tsc, of the JSX sources velvet/web and velvet/web/page. The tags themselves are in tags/, made from web-html/src by web-html/for_tsc.py;
// how the script itself is written is the writer's.
import type { Child, Key, Part } from "./index";
import type { Tags } from "./tags/lib";

export type * from "./tags/lib";

/** Another package may add tags, in the words that Velt has for it too: `declare module "velvet/web/jsx-runtime" { interface IntrinsicElements { … } }`. */
export interface IntrinsicElements extends Tags<Child | Child[]> {}
type Added = IntrinsicElements;

export namespace JSX {
  type Element = Part;
  interface ElementChildrenAttribute { children: {} }
  interface IntrinsicAttributes { key?: Key }
  interface IntrinsicElements extends Added {}
}
export declare const jsx: any, jsxs: any, Fragment: any;
