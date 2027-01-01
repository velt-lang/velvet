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
import type { Attributes, Plain } from "./global";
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
export type { Drawn } from "./svg";

/**
 * `C`: what may stand between the tags in the target. A target's `IntrinsicElements` extends this. All elements of the HTML standard but the
 * obsolete ones, each with the attributes that the standard gives it, and of SVG what pictures are drawn with. `data-…` and `aria-…` need no name here.
 */
export interface Tags<C> extends SvgTags<C> {
  html: Plain<C>;
  head: Plain<C>;
  body: Plain<C>;
  title: Plain<C>;
  article: Plain<C>;
  section: Plain<C>;
  nav: Plain<C>;
  aside: Plain<C>;
  h1: Plain<C>;
  h2: Plain<C>;
  h3: Plain<C>;
  h4: Plain<C>;
  h5: Plain<C>;
  h6: Plain<C>;
  hgroup: Plain<C>;
  header: Plain<C>;
  footer: Plain<C>;
  address: Plain<C>;
  main: Plain<C>;
  search: Plain<C>;
  p: Plain<C>;
  pre: Plain<C>;
  figure: Plain<C>;
  figcaption: Plain<C>;
  div: Plain<C>;
  dl: Plain<C>;
  dt: Plain<C>;
  dd: Plain<C>;
  ul: Plain<C>;
  menu: Plain<C>;
  em: Plain<C>;
  strong: Plain<C>;
  small: Plain<C>;
  s: Plain<C>;
  cite: Plain<C>;
  dfn: Plain<C>;
  abbr: Plain<C>;
  ruby: Plain<C>;
  rt: Plain<C>;
  rp: Plain<C>;
  code: Plain<C>;
  var: Plain<C>;
  samp: Plain<C>;
  kbd: Plain<C>;
  sub: Plain<C>;
  sup: Plain<C>;
  i: Plain<C>;
  b: Plain<C>;
  u: Plain<C>;
  mark: Plain<C>;
  bdi: Plain<C>;
  bdo: Plain<C>;
  span: Plain<C>;
  picture: Plain<C>;
  noscript: Plain<C>;
  table: Plain<C>;
  caption: Plain<C>;
  tbody: Plain<C>;
  thead: Plain<C>;
  tfoot: Plain<C>;
  tr: Plain<C>;
  legend: Plain<C>;
  datalist: Plain<C>;
  summary: Plain<C>;
  hr: Attributes<UiElement>;
  br: Attributes<UiElement>;
  wbr: Attributes<UiElement>;
  a: ATag<C>;
  blockquote: QuoteTag<C>;
  q: QuoteTag<C>;
  del: EditTag<C>;
  ins: EditTag<C>;
  ol: OlTag<C>;
  li: LiTag<C>;
  data: DataTag<C>;
  time: TimeTag<C>;
  colgroup: ColgroupTag<C>;
  col: ColTag;
  td: TdTag<C>;
  th: ThTag<C>;
  details: DetailsTag<C>;
  dialog: DialogTag<C>;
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
  form: FormTag<C>;
  label: LabelTag<C>;
  button: ButtonTag<C>;
  input: InputTag;
  select: SelectTag<C>;
  textarea: TextareaTag;
  optgroup: OptgroupTag<C>;
  option: OptionTag<C>;
  output: OutputTag<C>;
  progress: ProgressTag<C>;
  meter: MeterTag<C>;
  fieldset: FieldsetTag<C>;
}
