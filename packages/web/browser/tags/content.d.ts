// Made from packages/web-html/src/content.velt by packages/web-html/for_tsc.py: change it there.

import type { UiDialog, UiElement } from "./element";
import type { On, UiEvent } from "./event";
import type { Attributes, CrossOrigin, FetchPriority, Referrer } from "./global";
import type { Loads } from "./handlers";

export interface ATag<C> extends Attributes<UiElement> {
  href?: string;
  /** `_self`, `_blank`, `_parent`, `_top`, or a name. */
  target?: string;
  /** `true`: under the name it has; a text: under this one. */
  download?: string | boolean;
  ping?: string;
  rel?: string;
  hreflang?: string;
  type?: string;
  referrerpolicy?: Referrer;
  children?: C;
}

export interface QuoteTag<C> extends Attributes<UiElement> {
  cite?: string;
  children?: C;
}

export interface EditTag<C> extends Attributes<UiElement> {
  cite?: string;
  datetime?: string;
  children?: C;
}

export interface OlTag<C> extends Attributes<UiElement> {
  start?: number;
  reversed?: boolean;
  type?: "1" | "a" | "A" | "i" | "I";
  children?: C;
}

export interface LiTag<C> extends Attributes<UiElement> {
  value?: number;
  children?: C;
}

export interface DataTag<C> extends Attributes<UiElement> {
  value: string;
  children?: C;
}

export interface TimeTag<C> extends Attributes<UiElement> {
  datetime?: string;
  children?: C;
}

export interface ColTag extends Attributes<UiElement> {
  span?: number;
}

export interface ColgroupTag<C> extends Attributes<UiElement> {
  span?: number;
  children?: C;
}

export interface TdTag<C> extends Attributes<UiElement> {
  colspan?: number;
  rowspan?: number;
  headers?: string;
  children?: C;
}

export interface ThTag<C> extends Attributes<UiElement> {
  colspan?: number;
  rowspan?: number;
  headers?: string;
  scope?: "row" | "col" | "rowgroup" | "colgroup";
  abbr?: string;
  children?: C;
}

export interface DetailsTag<C> extends Attributes<UiElement> {
  open?: boolean;
  name?: string;
  children?: C;
}

/** `modal`: no attribute of HTML. A page opens such a dialog with `showModal()`, above all else, where it would show one that is `open`. */
export interface DialogTag<C> extends Attributes<UiDialog> {
  open?: boolean;
  modal?: boolean;
  closedby?: "any" | "closerequest" | "none";
  onClose?: On<UiEvent<UiDialog>>;
  /** Before it is closed by the Escape key or the like; `preventDefault()` keeps it open. */
  onCancel?: On<UiEvent<UiDialog>>;
  children?: C;
}

export interface BaseTag extends Attributes<UiElement> {
  href?: string;
  target?: string;
}

export interface LinkTag extends Attributes<UiElement>, Loads<UiElement> {
  href?: string;
  rel?: string;
  as?: "audio" | "audioworklet" | "document" | "embed" | "fetch" | "font" | "image" | "json" | "manifest" | "object" | "paintworklet" | "script" | "serviceworker" | "sharedworker" | "style" | "track" | "video" | "worker";
  crossorigin?: CrossOrigin;
  media?: string;
  hreflang?: string;
  type?: string;
  sizes?: string;
  imagesrcset?: string;
  imagesizes?: string;
  referrerpolicy?: Referrer;
  integrity?: string;
  blocking?: "render";
  color?: string;
  disabled?: boolean;
  fetchpriority?: FetchPriority;
}

export interface MetaTag extends Attributes<UiElement> {
  name?: string;
  "http-equiv"?: "content-language" | "content-type" | "default-style" | "refresh" | "x-ua-compatible" | "content-security-policy";
  content?: string;
  charset?: "utf-8" | "UTF-8";
  media?: string;
  /** Not HTML's: what other sites read of a page (`og:title`). */
  property?: string;
}

/**
 * What a `<script>` and a `<style>` take between their tags: nothing, and this text is what the error shows. A text that a program worked out would be escaped
 * as HTML there, which a browser doesn't read back in those two (`>` in CSS arrives as `&gt;`, JSON as `{&quot;a&quot;…`), and in a script that runs it would
 * stand as it is. A type can't tell such a text from one that stands in the source, so neither is taken until the compiler can tell them apart.
 */
export type NoText = "a <script> or <style> takes no text here: data for the page belongs in useData, a fixed script or style in the shell's head";

export interface StyleTag extends Attributes<UiElement>, Loads<UiElement> {
  media?: string;
  blocking?: "render";
  children?: NoText;
}

export interface ScriptTag extends Attributes<UiElement>, Loads<UiElement> {
  src?: string;
  /** `module`, `importmap`, `speculationrules`, or the kind of data that it holds. */
  type?: string;
  nomodule?: boolean;
  async?: boolean;
  defer?: boolean;
  crossorigin?: CrossOrigin;
  integrity?: string;
  referrerpolicy?: Referrer;
  blocking?: "render";
  fetchpriority?: FetchPriority;
  children?: NoText;
}

export interface SlotTag<C> extends Attributes<UiElement> {
  name?: string;
  onSlotChange?: On<UiEvent<UiElement>>;
  children?: C;
}

export interface TemplateTag<C> extends Attributes<UiElement> {
  shadowrootmode?: "open" | "closed";
  shadowrootdelegatesfocus?: boolean;
  shadowrootclonable?: boolean;
  shadowrootserializable?: boolean;
  children?: C;
}
