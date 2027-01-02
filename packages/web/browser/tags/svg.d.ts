// Made from packages/web-html/src/svg.velt by packages/web-html/for_tsc.py: change it there.

import type { UiElement } from "./element";
import type { Common } from "./global";
import type { FilterTags } from "./svg-filter";

type Length = number | string;
type Units = "userSpaceOnUse" | "objectBoundingBox";

/**
 * What every element of a picture may have. The names are SVG's own, as they stand in a file of it: `viewBox`, `stroke-width`, and no `strokeWidth`. A style's are
 * taken too, `style={{ strokeWidth: 2 }}`. What begins to move by itself (`animate`, `set`) isn't among the tags: it can turn a link into a script.
 */
export interface Drawn extends Common<UiElement> {
  fill?: string;
  stroke?: string;
  color?: string;
  opacity?: Length;
  transform?: string;
  display?: string;
  visibility?: string;
  mask?: string;
  filter?: string;
  cursor?: string;
  "fill-rule"?: "nonzero" | "evenodd";
  "fill-opacity"?: Length;
  "stroke-width"?: Length;
  "stroke-linecap"?: "butt" | "round" | "square";
  "stroke-linejoin"?: "miter" | "round" | "bevel";
  "stroke-dasharray"?: Length;
  "stroke-dashoffset"?: Length;
  "stroke-miterlimit"?: Length;
  "stroke-opacity"?: Length;
  "vector-effect"?: string;
  "clip-path"?: string;
  "clip-rule"?: "nonzero" | "evenodd";
  "marker-start"?: string;
  "marker-mid"?: string;
  "marker-end"?: string;
}

/** A group, or another element of a picture without attributes of its own. */
export interface DrawnGroup<C> extends Drawn {
  children?: C;
}

/** Where a text in a picture stands. */
export interface DrawnText<C> extends Drawn {
  x?: Length;
  y?: Length;
  dx?: Length;
  dy?: Length;
  rotate?: Length;
  textLength?: Length;
  lengthAdjust?: "spacing" | "spacingAndGlyphs";
  "text-anchor"?: "start" | "middle" | "end";
  "dominant-baseline"?: string;
  "font-family"?: string;
  "font-size"?: Length;
  "font-weight"?: Length;
  children?: C;
}

export interface SvgTag<C> extends Drawn {
  viewBox?: string;
  width?: Length;
  height?: Length;
  x?: Length;
  y?: Length;
  preserveAspectRatio?: string;
  xmlns?: string;
  children?: C;
}

export interface SymbolTag<C> extends Drawn {
  viewBox?: string;
  width?: Length;
  height?: Length;
  x?: Length;
  y?: Length;
  refX?: Length;
  refY?: Length;
  preserveAspectRatio?: string;
  children?: C;
}

export interface UseTag<C> extends Drawn {
  href?: string;
  x?: Length;
  y?: Length;
  width?: Length;
  height?: Length;
  children?: C;
}

export interface PathTag<C> extends Drawn {
  d?: string;
  pathLength?: Length;
  children?: C;
}

export interface CircleTag<C> extends Drawn {
  cx?: Length;
  cy?: Length;
  r?: Length;
  pathLength?: Length;
  children?: C;
}

export interface EllipseTag<C> extends Drawn {
  cx?: Length;
  cy?: Length;
  rx?: Length;
  ry?: Length;
  pathLength?: Length;
  children?: C;
}

export interface RectTag<C> extends Drawn {
  x?: Length;
  y?: Length;
  width?: Length;
  height?: Length;
  rx?: Length;
  ry?: Length;
  pathLength?: Length;
  children?: C;
}

export interface LineTag<C> extends Drawn {
  x1?: Length;
  y1?: Length;
  x2?: Length;
  y2?: Length;
  pathLength?: Length;
  children?: C;
}

export interface PointsTag<C> extends Drawn {
  points?: string;
  pathLength?: Length;
  children?: C;
}

export interface LinearGradientTag<C> extends Drawn {
  x1?: Length;
  y1?: Length;
  x2?: Length;
  y2?: Length;
  gradientUnits?: Units;
  gradientTransform?: string;
  spreadMethod?: "pad" | "reflect" | "repeat";
  href?: string;
  children?: C;
}

export interface RadialGradientTag<C> extends Drawn {
  cx?: Length;
  cy?: Length;
  r?: Length;
  fx?: Length;
  fy?: Length;
  fr?: Length;
  gradientUnits?: Units;
  gradientTransform?: string;
  spreadMethod?: "pad" | "reflect" | "repeat";
  href?: string;
  children?: C;
}

export interface StopTag<C> extends Drawn {
  offset?: Length;
  "stop-color"?: string;
  "stop-opacity"?: Length;
  children?: C;
}

export interface ClipPathTag<C> extends Drawn {
  clipPathUnits?: Units;
  children?: C;
}

export interface MaskTag<C> extends Drawn {
  x?: Length;
  y?: Length;
  width?: Length;
  height?: Length;
  maskUnits?: Units;
  maskContentUnits?: Units;
  children?: C;
}

/** A picture that fills a shape again and again: `fill="url(#dots)"`. `href`: another pattern whose attributes and children it takes over. */
export interface PatternTag<C> extends Drawn {
  x?: Length;
  y?: Length;
  width?: Length;
  height?: Length;
  viewBox?: string;
  preserveAspectRatio?: string;
  patternUnits?: Units;
  patternContentUnits?: Units;
  patternTransform?: string;
  href?: string;
  children?: C;
}

/** What stands at a line's ends and corners: `marker-end="url(#arrow)"` on the line. */
export interface MarkerTag<C> extends Drawn {
  markerWidth?: Length;
  markerHeight?: Length;
  refX?: Length;
  refY?: Length;
  orient?: Length;
  markerUnits?: "strokeWidth" | "userSpaceOnUse";
  viewBox?: string;
  preserveAspectRatio?: string;
  children?: C;
}

/** HTML inside a picture: what it holds are HTML's tags again. */
export interface ForeignObjectTag<C> extends Drawn {
  x?: Length;
  y?: Length;
  width?: Length;
  height?: Length;
  children?: C;
}

/** Of SVG what pictures are drawn with, and a filter with its steps. (`a`, `title` and `style` are HTML's too, and stand there.) */
export interface SvgTags<C> extends FilterTags<C> {
  svg: SvgTag<C>;
  g: DrawnGroup<C>;
  defs: DrawnGroup<C>;
  desc: DrawnGroup<C>;
  symbol: SymbolTag<C>;
  use: UseTag<C>;
  path: PathTag<C>;
  circle: CircleTag<C>;
  ellipse: EllipseTag<C>;
  rect: RectTag<C>;
  line: LineTag<C>;
  polyline: PointsTag<C>;
  polygon: PointsTag<C>;
  text: DrawnText<C>;
  tspan: DrawnText<C>;
  linearGradient: LinearGradientTag<C>;
  radialGradient: RadialGradientTag<C>;
  stop: StopTag<C>;
  clipPath: ClipPathTag<C>;
  mask: MaskTag<C>;
  pattern: PatternTag<C>;
  marker: MarkerTag<C>;
  foreignObject: ForeignObjectTag<C>;
}
