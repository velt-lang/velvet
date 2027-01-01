// Made from packages/web-html/src/embedded.velt by packages/web-html/for_tsc.py: change it there.

import type { UiElement, UiMedia } from "./element";
import type { On, UiEvent } from "./event";
import type { Attributes, CrossOrigin, FetchPriority, Loading, Preload, Referrer } from "./global";
import type { Loads, Plays } from "./handlers";

/** Widths and heights are whole numbers of CSS pixels: a percentage is a style's. */
export interface ImgTag extends Attributes<UiElement>, Loads<UiElement> {
  src?: string;
  alt?: string;
  srcset?: string;
  sizes?: string;
  crossorigin?: CrossOrigin;
  usemap?: string;
  ismap?: boolean;
  width?: number;
  height?: number;
  referrerpolicy?: Referrer;
  decoding?: "sync" | "async" | "auto";
  loading?: Loading;
  fetchpriority?: FetchPriority;
}

/** Without `srcdoc`: a page in an attribute is markup that nothing here has looked at. */
export interface IframeTag<C> extends Attributes<UiElement>, Loads<UiElement> {
  src?: string;
  name?: string;
  /** What it may do, as words with spaces between them; "": nothing of it. */
  sandbox?: string;
  allow?: string;
  allowfullscreen?: boolean;
  width?: number;
  height?: number;
  referrerpolicy?: Referrer;
  loading?: Loading;
  children?: C;
}

export interface EmbedTag extends Attributes<UiElement>, Loads<UiElement> {
  src?: string;
  type?: string;
  width?: number;
  height?: number;
}

export interface ObjectTag<C> extends Attributes<UiElement>, Loads<UiElement> {
  data?: string;
  type?: string;
  name?: string;
  form?: string;
  width?: number;
  height?: number;
  children?: C;
}

export interface VideoTag<C> extends Attributes<UiMedia>, Plays<UiMedia> {
  src?: string;
  crossorigin?: CrossOrigin;
  poster?: string;
  preload?: Preload;
  autoplay?: boolean;
  playsinline?: boolean;
  loop?: boolean;
  muted?: boolean;
  controls?: boolean;
  width?: number;
  height?: number;
  children?: C;
}

export interface AudioTag<C> extends Attributes<UiMedia>, Plays<UiMedia> {
  src?: string;
  crossorigin?: CrossOrigin;
  preload?: Preload;
  autoplay?: boolean;
  loop?: boolean;
  muted?: boolean;
  controls?: boolean;
  children?: C;
}

export interface SourceTag extends Attributes<UiElement> {
  type?: string;
  media?: string;
  src?: string;
  srcset?: string;
  sizes?: string;
  width?: number;
  height?: number;
}

export interface TrackTag extends Attributes<UiElement> {
  src?: string;
  kind?: "subtitles" | "captions" | "descriptions" | "chapters" | "metadata";
  srclang?: string;
  label?: string;
  default?: boolean;
  onCueChange?: On<UiEvent<UiElement>>;
}

export interface MapTag<C> extends Attributes<UiElement> {
  name?: string;
  children?: C;
}

export interface AreaTag extends Attributes<UiElement> {
  alt?: string;
  coords?: string;
  shape?: "circle" | "default" | "poly" | "rect";
  href?: string;
  target?: string;
  download?: string | boolean;
  ping?: string;
  rel?: string;
  referrerpolicy?: Referrer;
}

export interface CanvasTag<C> extends Attributes<UiElement> {
  width?: number;
  height?: number;
  children?: C;
}
