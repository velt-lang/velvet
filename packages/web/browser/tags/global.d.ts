// Made from packages/web-html/src/global.velt by packages/web-html/for_tsc.py: change it there.

import type { TrustedHtml } from "../trusted";
import type { Ref } from "../index";
import type { Aria } from "./aria";
import type { UiElement } from "./element";
import type { Style } from "./event";
import type { Handlers } from "./handlers";

/**
 * What an element of HTML and one of a picture both may have. An attribute that is `null`, `undefined` or `false` is left out. `E`: the tag's element, which a
 * `ref` on it has: `const box = ref<UiDialog>();` … `<dialog ref={box}>` … `box.current?.showModal()`. In a file for a page alone a `ref<HTMLDialogElement>()` is one too.
 */
export interface Common<E> extends Handlers<E>, Aria {
  key?: string | number;
  ref?: Ref<E>;
  id?: string;
  class?: string;
  style?: Style | string;
  lang?: string;
  tabindex?: number;
  autofocus?: boolean;
  nonce?: string;
}

/**
 * One of these stands on every tag of HTML. Where the standard has words for an attribute, they are its type: `draggable` and `spellcheck` are "true" or
 * "false" and no truth, since `true` is written as the bare name, which means nothing for `draggable`, and `false` is left out, which turns nothing off.
 */
export interface Attributes<E> extends Common<E> {
  title?: string;
  dir?: "ltr" | "rtl" | "auto";
  hidden?: boolean | "until-found";
  inert?: boolean;
  accesskey?: string;
  autocapitalize?: "off" | "none" | "on" | "sentences" | "words" | "characters";
  autocorrect?: "on" | "off";
  /** `true` is "true"; `false` leaves it out, and the element is as what it stands in. */
  contenteditable?: boolean | "true" | "false" | "plaintext-only";
  draggable?: "true" | "false";
  enterkeyhint?: "enter" | "done" | "go" | "next" | "previous" | "search" | "send";
  inputmode?: "none" | "text" | "tel" | "url" | "email" | "numeric" | "decimal" | "search";
  itemid?: string;
  itemprop?: string;
  itemref?: string;
  itemscope?: boolean;
  itemtype?: string;
  part?: string;
  /** `true` is "auto". */
  popover?: boolean | "auto" | "manual" | "hint";
  slot?: string;
  spellcheck?: "true" | "false";
  translate?: "yes" | "no";
  writingsuggestions?: "true" | "false";
}

/** A tag that has no attribute of its own. */
export interface Plain<C> extends Attributes<UiElement> {
  children?: C;
}

/** What a tag whose content is HTML may have in place of children: a text that its author vouches for as HTML (`trustedHtml`). Never both. */
export interface Vouched {
  html?: TrustedHtml;
}

/** A tag with nothing of its own whose content is HTML: children, or `html`. */
export interface Holds<C> extends Plain<C>, Vouched {}

/** `true` is "anonymous". */
export type CrossOrigin = boolean | "anonymous" | "use-credentials";
export type FetchPriority = "high" | "low" | "auto";
export type Loading = "lazy" | "eager";
export type Preload = "none" | "metadata" | "auto";
export type Referrer =
  | "no-referrer"
  | "no-referrer-when-downgrade"
  | "same-origin"
  | "origin"
  | "strict-origin"
  | "origin-when-cross-origin"
  | "strict-origin-when-cross-origin"
  | "unsafe-url";
/** How a form is sent. (HTML takes capitals too; these two are the ones that are written.) */
export type Method = "get" | "post" | "dialog" | "GET" | "POST";
export type Enctype = "application/x-www-form-urlencoded" | "multipart/form-data" | "text/plain";
