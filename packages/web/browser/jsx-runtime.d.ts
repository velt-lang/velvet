// A page's tags, for tsc, of the JSX sources velvet/web and velvet/web/page. The tags themselves are in tags/, made from web-html/src by web-html/for_tsc.py;
// how the script itself is written is the writer's.
import type { Child, Key, Part } from "./index";
import type { Tags } from "./tags/lib";

export type { Attributes, Common, Drawn, Handler, InputAttributes, Style, Tags, UiDialog, UiElement, UiEvent, UiForm, UiInput, UiSelect, UiTextarea } from "./tags/lib";

export namespace JSX {
  type Element = Part;
  interface ElementChildrenAttribute { children: {} }
  interface IntrinsicAttributes { key?: Key }
  interface IntrinsicElements extends Tags<Child | Child[]> {}
}
export declare const jsx: any, jsxs: any, Fragment: any;
