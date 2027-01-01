// Made from packages/web-html/src/svg-filter.velt by packages/web-html/for_tsc.py: change it there.

import type { UiElement } from "./element";
import type { Style } from "./event";
import type { Ref } from "../index";

type Length = number | string;
type Units = "userSpaceOnUse" | "objectBoundingBox";
type Channel = "R" | "G" | "B" | "A";

/**
 * What a filter and its steps have of what every element has. None of them is ever drawn by itself, so no pointer finds one and nobody reads one aloud: there
 * is no handler and no `aria-…` here. (That keeps them cheap as well: each app's check reads these types.)
 */
export interface Unseen {
  key?: string | number;
  ref?: Ref<UiElement>;
  id?: string;
  class?: string;
  style?: Style | string;
}

export interface FilterTag<C> extends Unseen {
  x?: Length;
  y?: Length;
  width?: Length;
  height?: Length;
  filterUnits?: Units;
  primitiveUnits?: Units;
  children?: C;
}

/**
 * What every step of a filter may have: where it works, what it takes (`in`: "SourceGraphic", "SourceAlpha" or another step's `result`) and the name
 * of what it gives. `feImage` isn't among the steps: it loads an address. Nor are the lights and `feConvolveMatrix`, until somebody needs them.
 */
export interface FilterStep extends Unseen {
  x?: Length;
  y?: Length;
  width?: Length;
  height?: Length;
  "in"?: string;
  result?: string;
}

export interface FeGaussianBlurTag<C> extends FilterStep {
  stdDeviation?: Length;
  edgeMode?: "duplicate" | "wrap" | "none";
  children?: C;
}

export interface FeOffsetTag<C> extends FilterStep {
  dx?: Length;
  dy?: Length;
  children?: C;
}

export interface FeBlendTag<C> extends FilterStep {
  in2?: string;
  mode?: "normal" | "multiply" | "screen" | "overlay" | "darken" | "lighten" | "color-dodge" | "color-burn" | "hard-light" | "soft-light" | "difference" | "exclusion" | "hue" | "saturation" | "color" | "luminosity";
  children?: C;
}

export interface FeColorMatrixTag<C> extends FilterStep {
  type?: "matrix" | "saturate" | "hueRotate" | "luminanceToAlpha";
  values?: Length;
  children?: C;
}

export interface FeFloodTag<C> extends FilterStep {
  "flood-color"?: string;
  "flood-opacity"?: Length;
  children?: C;
}

export interface FeCompositeTag<C> extends FilterStep {
  in2?: string;
  operator?: "over" | "in" | "out" | "atop" | "xor" | "lighter" | "arithmetic";
  k1?: Length;
  k2?: Length;
  k3?: Length;
  k4?: Length;
  children?: C;
}

/** `feMerge`, `feTile`, `feComponentTransfer` and `feMergeNode`: a step with nothing of its own. */
export interface FePlainTag<C> extends FilterStep {
  children?: C;
}

export interface FeDropShadowTag<C> extends FilterStep {
  dx?: Length;
  dy?: Length;
  stdDeviation?: Length;
  "flood-color"?: string;
  "flood-opacity"?: Length;
  children?: C;
}

export interface FeMorphologyTag<C> extends FilterStep {
  operator?: "erode" | "dilate";
  radius?: Length;
  children?: C;
}

export interface FeTurbulenceTag<C> extends FilterStep {
  type?: "fractalNoise" | "turbulence";
  baseFrequency?: Length;
  numOctaves?: number;
  seed?: number;
  stitchTiles?: "stitch" | "noStitch";
  children?: C;
}

export interface FeDisplacementMapTag<C> extends FilterStep {
  in2?: string;
  scale?: number;
  xChannelSelector?: Channel;
  yChannelSelector?: Channel;
  children?: C;
}

/** `feFuncR`, `feFuncG`, `feFuncB` and `feFuncA`: how one channel is changed, inside `feComponentTransfer`. */
export interface FeFuncTag<C> extends Unseen {
  type?: "identity" | "table" | "discrete" | "linear" | "gamma";
  tableValues?: Length;
  slope?: number;
  intercept?: number;
  amplitude?: number;
  exponent?: number;
  offset?: number;
  children?: C;
}

/** A filter and its steps. */
export interface FilterTags<C> {
  filter: FilterTag<C>;
  feGaussianBlur: FeGaussianBlurTag<C>;
  feOffset: FeOffsetTag<C>;
  feBlend: FeBlendTag<C>;
  feColorMatrix: FeColorMatrixTag<C>;
  feFlood: FeFloodTag<C>;
  feComposite: FeCompositeTag<C>;
  feMerge: FePlainTag<C>;
  feMergeNode: FePlainTag<C>;
  feTile: FePlainTag<C>;
  feDropShadow: FeDropShadowTag<C>;
  feMorphology: FeMorphologyTag<C>;
  feTurbulence: FeTurbulenceTag<C>;
  feDisplacementMap: FeDisplacementMapTag<C>;
  feComponentTransfer: FePlainTag<C>;
  feFuncR: FeFuncTag<C>;
  feFuncG: FeFuncTag<C>;
  feFuncB: FeFuncTag<C>;
  feFuncA: FeFuncTag<C>;
}
