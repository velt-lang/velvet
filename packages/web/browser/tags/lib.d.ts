// Made from packages/web-html/src/lib.velt by packages/web-html/for_tsc.py: change it there.

import type {
  ATag,
  BaseTag,
  ColgroupTag,
  ColTag,
  DataTag,
  DetailsTag,
  DialogTag,
  EditTag,
  LinkTag,
  LiTag,
  MetaTag,
  OlTag,
  QuoteTag,
  ScriptTag,
  SlotTag,
  StyleTag,
  TdTag,
  TemplateTag,
  ThTag,
  TimeTag,
} from "./content";
import type { UiElement } from "./element";
import type {
  AreaTag,
  AudioTag,
  CanvasTag,
  EmbedTag,
  IframeTag,
  ImgTag,
  MapTag,
  ObjectTag,
  SourceTag,
  TrackTag,
  VideoTag,
} from "./embedded";
import type {
  ButtonTag,
  FieldsetTag,
  FormTag,
  InputTag,
  LabelTag,
  MeterTag,
  OptgroupTag,
  OptionTag,
  OutputTag,
  ProgressTag,
  SelectTag,
  TextareaTag,
} from "./forms";
import type { Attributes, Holds, Plain, Vouched } from "./global";
import type { SvgTags } from "./svg";

export type { Aria, Role, Said } from "./aria";
export type {
  UiDialog,
  UiElement,
  UiForm,
  UiInput,
  UiMedia,
  UiSelect,
  UiTextarea,
} from "./element";
export type {
  Handler,
  On,
  Style,
  UiAnimationEvent,
  UiCompositionEvent,
  UiEvent,
  UiInputEvent,
  UiKeyEvent,
  UiMouseEvent,
  UiPointerEvent,
  UiSubmitEvent,
  UiToggleEvent,
  UiTransitionEvent,
  UiWheelEvent,
} from "./event";
export type { InputAttributes } from "./forms";
export type { Attributes, Common } from "./global";
export { TrustedHtml, trustedHtml } from "../trusted";
export type { Drawn } from "./svg";

/**
 * `C`: what may stand between the tags in the target. A target's `IntrinsicElements` extends this. All elements of the HTML standard but the
 * obsolete ones, each with the attributes that the standard gives it, and of SVG what pictures are drawn with. `data-…` and `aria-…` need no name here.
 */
export interface Tags<C> extends SvgTags<C> {
  html: Plain<C>;
  head: Plain<C>;
  body: Holds<C>;
  title: Plain<C>;
  article: Holds<C>;
  section: Holds<C>;
  nav: Holds<C>;
  aside: Holds<C>;
  h1: Holds<C>;
  h2: Holds<C>;
  h3: Holds<C>;
  h4: Holds<C>;
  h5: Holds<C>;
  h6: Holds<C>;
  hgroup: Holds<C>;
  header: Holds<C>;
  footer: Holds<C>;
  address: Holds<C>;
  main: Holds<C>;
  search: Holds<C>;
  p: Holds<C>;
  pre: Holds<C>;
  figure: Holds<C>;
  figcaption: Holds<C>;
  div: Holds<C>;
  dl: Holds<C>;
  dt: Holds<C>;
  dd: Holds<C>;
  ul: Holds<C>;
  menu: Holds<C>;
  em: Holds<C>;
  strong: Holds<C>;
  small: Holds<C>;
  s: Holds<C>;
  cite: Holds<C>;
  dfn: Holds<C>;
  abbr: Holds<C>;
  ruby: Holds<C>;
  rt: Holds<C>;
  rp: Holds<C>;
  code: Holds<C>;
  var: Holds<C>;
  samp: Holds<C>;
  kbd: Holds<C>;
  sub: Holds<C>;
  sup: Holds<C>;
  i: Holds<C>;
  b: Holds<C>;
  u: Holds<C>;
  mark: Holds<C>;
  bdi: Holds<C>;
  bdo: Holds<C>;
  span: Holds<C>;
  picture: Plain<C>;
  noscript: Plain<C>;
  table: Holds<C>;
  caption: Holds<C>;
  tbody: Holds<C>;
  thead: Holds<C>;
  tfoot: Holds<C>;
  tr: Holds<C>;
  legend: Holds<C>;
  datalist: Plain<C>;
  summary: Holds<C>;
  hr: Attributes<UiElement>;
  br: Attributes<UiElement>;
  wbr: Attributes<UiElement>;
  a: ATag<C> & Vouched;
  blockquote: QuoteTag<C> & Vouched;
  q: QuoteTag<C> & Vouched;
  del: EditTag<C> & Vouched;
  ins: EditTag<C> & Vouched;
  ol: OlTag<C> & Vouched;
  li: LiTag<C> & Vouched;
  data: DataTag<C> & Vouched;
  time: TimeTag<C> & Vouched;
  colgroup: ColgroupTag<C>;
  col: ColTag;
  td: TdTag<C> & Vouched;
  th: ThTag<C> & Vouched;
  details: DetailsTag<C> & Vouched;
  dialog: DialogTag<C> & Vouched;
  base: BaseTag;
  link: LinkTag;
  meta: MetaTag;
  style: StyleTag<C>;
  script: ScriptTag<C>;
  slot: SlotTag<C>;
  template: TemplateTag<C>;
  img: ImgTag;
  iframe: IframeTag<C>;
  embed: EmbedTag;
  object: ObjectTag<C>;
  video: VideoTag<C>;
  audio: AudioTag<C>;
  source: SourceTag;
  track: TrackTag;
  map: MapTag<C>;
  area: AreaTag;
  canvas: CanvasTag<C>;
  form: FormTag<C> & Vouched;
  label: LabelTag<C> & Vouched;
  button: ButtonTag<C> & Vouched;
  input: InputTag;
  select: SelectTag<C>;
  textarea: TextareaTag;
  optgroup: OptgroupTag<C>;
  option: OptionTag<C>;
  output: OutputTag<C> & Vouched;
  progress: ProgressTag<C> & Vouched;
  meter: MeterTag<C> & Vouched;
  fieldset: FieldsetTag<C> & Vouched;
}
