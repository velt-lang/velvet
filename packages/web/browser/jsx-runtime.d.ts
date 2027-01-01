// A page's tags, for tsc, of the JSX sources velvet/web and velvet/web/page: made from web-html/src/lib.velt by html/for_tsc.py; how the script itself is written is the writer's.
import type { Bound, Child, Key, Part, Ref, TrustedHtml } from "./index";

export interface UiEvent { readonly currentTarget: { value: string; checked: boolean }; readonly key: string; preventDefault(): void; stopPropagation(): void }
export type Handler = (e: UiEvent) => void | Promise<void>;
export type Style = Record<string, string | number>;
// from web-html/src/lib.velt
/**
 * One of these stands on every tag. An attribute that is `null`, `undefined` or `false` is left out. `E`: the tag's element, which a `ref` on it has:
 * `const box = ref<UiDialog>();` … `<dialog ref={box}>` … `box.current?.showModal()`. In a file for a page alone a `ref<HTMLDialogElement>()` is one too.
 */
export interface Attributes<E> {
  key?: string | number;
  id?: string;
  class?: string;
  title?: string;
  hidden?: boolean;
  style?: Style | string;
  role?: string;
  lang?: string;
  dir?: string;
  draggable?: boolean;
  contenteditable?: boolean;
  inert?: boolean;
  popover?: string;
  tabIndex?: number;
  ref?: Ref<E>;
  onClick?: Handler;
  onKeyDown?: Handler;
  onFocus?: Handler;
  onBlur?: Handler;
}

/** What an `<input>`, a `<textarea>` and a `<select>` may have. `model`: two ways between the input and a signal, or a view of one (`trimmed`, `numeric`). A number that may be null is refused as it is: an empty
 * field could mean null or nothing, and `numberOrNull(age)` says which. What was typed before the page came alive is kept. */
export interface Fields<E> extends Attributes<E> {
  name?: string;
  type?: string;
  placeholder?: string;
  required?: boolean;
  readonly?: boolean;
  multiple?: boolean;
  min?: number | string;
  max?: number | string;
  step?: number | string;
  minlength?: number;
  maxlength?: number;
  pattern?: string;
  autocomplete?: string;
  autofocus?: boolean;
  accept?: string;
  list?: string;
  form?: string;
  rows?: number;
  cols?: number;
  disabled?: boolean;
  /**
   * A text; for `type="number"` a number too (what is no number leaves it as it was); for a checkbox true or false, or the list of the
   * `value`s that are ticked. A function that reads one field, `() => form.name`, is that field.
   */
  model?: Bound<string> | Bound<number> | Bound<boolean> | Bound<string[]>;
  /** Of a radio button: the text that `model` has when it is chosen. Of a checkbox for a list: its entry. */
  value?: string;
  onInput?: Handler;
  onChange?: Handler;
}

/** An `<input>`'s attributes. */
export interface InputAttributes extends Fields<UiInput> {}

/**
 * An element of the page, as far as a file for a page and a server may name it: what a `ref` on a tag has once the page shows it. In a browser it is the
 * element itself, and a file for a page alone may take all of it (`ref<HTMLInputElement>()`). On a server a ref stays empty.
 */
export interface UiElement {
  readonly tagName: string;
  focus(): void;
  blur(): void;
  scrollIntoView(): void;
}

/** What says whether a field holds what it may. */
export interface UiChecked extends UiElement {
  readonly validationMessage: string;
  checkValidity(): boolean;
  reportValidity(): boolean;
  /** "": nothing is wrong with it. */
  setCustomValidity(wrong: string): void;
}

export interface UiInput extends UiChecked {
  value: string;
  checked: boolean;
  /** Marks all of its text. */
  select(): void;
}

export interface UiTextarea extends UiChecked {
  value: string;
  select(): void;
}

export interface UiSelect extends UiChecked {
  value: string;
}

export interface UiForm extends UiElement {
  checkValidity(): boolean;
  reportValidity(): boolean;
  /** As a press on its button: checked first, and its `onSubmit` runs. */
  requestSubmit(): void;
  reset(): void;
}

export interface UiDialog extends UiElement {
  readonly open: boolean;
  /** What `close` was given. */
  returnValue: string;
  show(): void;
  /** Above all else on the page, which can't be used until it is closed. */
  showModal(): void;
  close(returnValue?: string): void;
}

/**
 * What every element of a picture may have. The names are SVG's own, as they stand in a file of it: `viewBox`, `stroke-width`, and no `strokeWidth`. A style's are
 * taken too, `style={{ strokeWidth: 2 }}`. What begins to move by itself (`animate`, `set`) isn't among the tags: it can turn a link into a script.
 */
export interface Drawn extends Attributes<UiElement> {
  fill?: string;
  stroke?: string;
  color?: string;
  opacity?: number | string;
  transform?: string;
  display?: string;
  visibility?: string;
  mask?: string;
  filter?: string;
  cursor?: string;
  "fill-rule"?: "nonzero" | "evenodd";
  "fill-opacity"?: number | string;
  "stroke-width"?: number | string;
  "stroke-linecap"?: "butt" | "round" | "square";
  "stroke-linejoin"?: "miter" | "round" | "bevel";
  "stroke-dasharray"?: number | string;
  "stroke-dashoffset"?: number | string;
  "stroke-miterlimit"?: number | string;
  "stroke-opacity"?: number | string;
  "vector-effect"?: string;
  "clip-path"?: string;
  "clip-rule"?: "nonzero" | "evenodd";
}

/** Where a text in a picture stands. */
export interface DrawnText extends Drawn {
  x?: number | string;
  y?: number | string;
  dx?: number | string;
  dy?: number | string;
  rotate?: number | string;
  textLength?: number | string;
  lengthAdjust?: "spacing" | "spacingAndGlyphs";
  "text-anchor"?: "start" | "middle" | "end";
  "dominant-baseline"?: string;
  "font-family"?: string;
  "font-size"?: number | string;
  "font-weight"?: number | string;
}

/**
 * `C`: what may stand between the tags in the target. A target's `IntrinsicElements` extends this. All elements of the HTML
 * standard but the obsolete ones, and of SVG what pictures are drawn with (`a`, `title` and `style` are HTML's too); of attributes those with a name of their own
 * here, `data-…` and `aria-…` need none.
 */
export interface Tags<C> {
  html: Attributes<UiElement> & { children?: C };
  head: Attributes<UiElement> & { children?: C };
  body: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  title: Attributes<UiElement> & { children?: C };
  article: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  section: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  nav: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  aside: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  h1: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  h2: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  h3: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  h4: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  h5: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  h6: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  hgroup: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  header: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  footer: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  address: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  main: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  search: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  p: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  pre: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  figure: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  figcaption: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  div: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  dl: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  dt: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  dd: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  ul: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  menu: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  em: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  strong: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  small: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  s: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  cite: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  dfn: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  abbr: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  ruby: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  rt: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  rp: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  code: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  var: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  samp: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  kbd: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  sub: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  sup: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  i: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  b: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  u: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  mark: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  bdi: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  bdo: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  span: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  picture: Attributes<UiElement> & { children?: C };
  noscript: Attributes<UiElement> & { children?: C };
  table: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  caption: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  colgroup: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  tbody: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  thead: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  tfoot: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  tr: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  legend: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  datalist: Attributes<UiElement> & { children?: C };
  summary: Attributes<UiElement> & { children?: C; html?: TrustedHtml };
  template: Attributes<UiElement> & { children?: C };
  a: Attributes<UiElement> & {
    href?: string;
    target?: string;
    rel?: string;
    download?: string | boolean;
    hreflang?: string;
    children?: C; html?: TrustedHtml;
  };
  blockquote: Attributes<UiElement> & { cite?: string; children?: C; html?: TrustedHtml };
  q: Attributes<UiElement> & { cite?: string; children?: C; html?: TrustedHtml };
  del: Attributes<UiElement> & { cite?: string; datetime?: string; children?: C; html?: TrustedHtml };
  ins: Attributes<UiElement> & { cite?: string; datetime?: string; children?: C; html?: TrustedHtml };
  ol: Attributes<UiElement> & { start?: number; reversed?: boolean; type?: string; children?: C; html?: TrustedHtml };
  li: Attributes<UiElement> & { value?: number; children?: C; html?: TrustedHtml };
  data: Attributes<UiElement> & { value: string; children?: C; html?: TrustedHtml };
  time: Attributes<UiElement> & { datetime?: string; children?: C; html?: TrustedHtml };
  iframe: Attributes<UiElement> & {
    src?: string;
    name?: string;
    width?: number | string;
    height?: number | string;
    allow?: string;
    loading?: "lazy" | "eager";
    sandbox?: string;
    children?: C;
  };
  object: Attributes<UiElement> & {
    data?: string;
    type?: string;
    width?: number | string;
    height?: number | string;
    children?: C;
  };
  video: Attributes<UiElement> & {
    src?: string;
    poster?: string;
    controls?: boolean;
    autoplay?: boolean;
    loop?: boolean;
    muted?: boolean;
    playsinline?: boolean;
    preload?: string;
    width?: number | string;
    height?: number | string;
    children?: C;
  };
  audio: Attributes<UiElement> & {
    src?: string;
    controls?: boolean;
    autoplay?: boolean;
    loop?: boolean;
    muted?: boolean;
    preload?: string;
    children?: C;
  };
  map: Attributes<UiElement> & { name?: string; children?: C };
  canvas: Attributes<UiElement> & {
    width?: number | string;
    height?: number | string;
    children?: C;
  };
  td: Attributes<UiElement> & {
    colspan?: number;
    rowspan?: number;
    headers?: string;
    children?: C; html?: TrustedHtml;
  };
  th: Attributes<UiElement> & {
    colspan?: number;
    rowspan?: number;
    scope?: string;
    headers?: string;
    abbr?: string;
    children?: C; html?: TrustedHtml;
  };
  form: Attributes<UiForm> & {
    action?: string;
    method?: string;
    enctype?: string;
    autocomplete?: string;
    novalidate?: boolean;
    target?: string;
    name?: string;
    onSubmit?: Handler;
    onReset?: Handler;
    children?: C; html?: TrustedHtml;
  };
  label: Attributes<UiElement> & { for?: string; children?: C; html?: TrustedHtml };
  button: Attributes<UiElement> & {
    type?: "button" | "submit" | "reset";
    disabled?: boolean;
    name?: string;
    value?: string;
    form?: string;
    formaction?: string;
    popovertarget?: string;
    children?: C; html?: TrustedHtml;
  };
  optgroup: Attributes<UiElement> & { label?: string; disabled?: boolean; children?: C };
  option: Attributes<UiElement> & {
    value?: string;
    label?: string;
    disabled?: boolean;
    selected?: boolean;
    children?: C;
  };
  output: Attributes<UiElement> & { for?: string; name?: string; form?: string; children?: C; html?: TrustedHtml };
  progress: Attributes<UiElement> & { value?: number; max?: number; children?: C; html?: TrustedHtml };
  meter: Attributes<UiElement> & {
    value?: number;
    min?: number;
    max?: number;
    low?: number;
    high?: number;
    optimum?: number;
    children?: C; html?: TrustedHtml;
  };
  fieldset: Attributes<UiElement> & {
    disabled?: boolean;
    name?: string;
    form?: string;
    children?: C; html?: TrustedHtml;
  };
  details: Attributes<UiElement> & {
    open?: boolean;
    name?: string;
    onToggle?: Handler;
    children?: C; html?: TrustedHtml;
  };
  /** `modal`: no attribute of HTML. A page opens such a dialog with `showModal()`, above all else, where it would show one that is `open`. */
  dialog: Attributes<UiDialog> & {
    open?: boolean;
    modal?: boolean;
    onClose?: Handler;
    onCancel?: Handler;
    children?: C; html?: TrustedHtml;
  };
  script: Attributes<UiElement> & {
    src?: string;
    type?: string;
    async?: boolean;
    defer?: boolean;
    nonce?: string;
    children?: C;
  };
  style: Attributes<UiElement> & { media?: string; nonce?: string; children?: C };
  slot: Attributes<UiElement> & { name?: string; children?: C };
  base: Attributes<UiElement> & { href?: string; target?: string };
  link: Attributes<UiElement> & {
    rel?: string;
    href?: string;
    as?: string;
    type?: string;
    media?: string;
    sizes?: string;
    crossorigin?: string;
    integrity?: string;
  };
  meta: Attributes<UiElement> & {
    name?: string;
    content?: string;
    charset?: string;
    property?: string;
  };
  hr: Attributes<UiElement>;
  br: Attributes<UiElement>;
  wbr: Attributes<UiElement>;
  col: Attributes<UiElement> & { span?: number };
  img: Attributes<UiElement> & {
    src?: string;
    alt?: string;
    srcset?: string;
    sizes?: string;
    width?: number | string;
    height?: number | string;
    loading?: "lazy" | "eager";
    decoding?: string;
    onLoad?: Handler;
    onError?: Handler;
  };
  source: Attributes<UiElement> & {
    src?: string;
    srcset?: string;
    type?: string;
    media?: string;
    sizes?: string;
  };
  track: Attributes<UiElement> & {
    src?: string;
    kind?: string;
    srclang?: string;
    label?: string;
    default?: boolean;
  };
  embed: Attributes<UiElement> & {
    src?: string;
    type?: string;
    width?: number | string;
    height?: number | string;
  };
  area: Attributes<UiElement> & { href?: string; alt?: string; coords?: string; shape?: string };
  input: InputAttributes;
  textarea: Fields<UiTextarea>;
  select: Fields<UiSelect> & { children?: C };
  svg: Drawn & {
    viewBox?: string;
    width?: number | string;
    height?: number | string;
    x?: number | string;
    y?: number | string;
    preserveAspectRatio?: string;
    xmlns?: string;
    children?: C;
  };
  g: Drawn & { children?: C };
  defs: Drawn & { children?: C };
  desc: Drawn & { children?: C };
  symbol: Drawn & {
    viewBox?: string;
    width?: number | string;
    height?: number | string;
    x?: number | string;
    y?: number | string;
    refX?: number | string;
    refY?: number | string;
    preserveAspectRatio?: string;
    children?: C;
  };
  use: Drawn & {
    href?: string;
    x?: number | string;
    y?: number | string;
    width?: number | string;
    height?: number | string;
    children?: C;
  };
  path: Drawn & { d?: string; pathLength?: number | string; children?: C };
  circle: Drawn & {
    cx?: number | string;
    cy?: number | string;
    r?: number | string;
    pathLength?: number | string;
    children?: C;
  };
  ellipse: Drawn & {
    cx?: number | string;
    cy?: number | string;
    rx?: number | string;
    ry?: number | string;
    pathLength?: number | string;
    children?: C;
  };
  rect: Drawn & {
    x?: number | string;
    y?: number | string;
    width?: number | string;
    height?: number | string;
    rx?: number | string;
    ry?: number | string;
    pathLength?: number | string;
    children?: C;
  };
  line: Drawn & {
    x1?: number | string;
    y1?: number | string;
    x2?: number | string;
    y2?: number | string;
    pathLength?: number | string;
    children?: C;
  };
  polyline: Drawn & { points?: string; pathLength?: number | string; children?: C };
  polygon: Drawn & { points?: string; pathLength?: number | string; children?: C };
  text: DrawnText & { children?: C };
  tspan: DrawnText & { children?: C };
  linearGradient: Drawn & {
    x1?: number | string;
    y1?: number | string;
    x2?: number | string;
    y2?: number | string;
    gradientUnits?: "userSpaceOnUse" | "objectBoundingBox";
    gradientTransform?: string;
    spreadMethod?: "pad" | "reflect" | "repeat";
    href?: string;
    children?: C;
  };
  radialGradient: Drawn & {
    cx?: number | string;
    cy?: number | string;
    r?: number | string;
    fx?: number | string;
    fy?: number | string;
    fr?: number | string;
    gradientUnits?: "userSpaceOnUse" | "objectBoundingBox";
    gradientTransform?: string;
    spreadMethod?: "pad" | "reflect" | "repeat";
    href?: string;
    children?: C;
  };
  stop: Drawn & {
    offset?: number | string;
    "stop-color"?: string;
    "stop-opacity"?: number | string;
    children?: C;
  };
  clipPath: Drawn & { clipPathUnits?: "userSpaceOnUse" | "objectBoundingBox"; children?: C };
  mask: Drawn & {
    x?: number | string;
    y?: number | string;
    width?: number | string;
    height?: number | string;
    maskUnits?: "userSpaceOnUse" | "objectBoundingBox";
    maskContentUnits?: "userSpaceOnUse" | "objectBoundingBox";
    children?: C;
  };
}

export namespace JSX {
  type Element = Part;
  interface ElementChildrenAttribute { children: {} }
  interface IntrinsicAttributes { key?: Key }
  interface IntrinsicElements extends Tags<Child | Child[]> {}
}
export declare const jsx: any, jsxs: any, Fragment: any;
