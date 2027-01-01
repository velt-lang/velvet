/** @jsxImportSource velvet/web */
// For both checkers: a package adds a tag of its own, with what every tag has and its own attributes. `tsc` checks them by that type. Velt takes all
// attributes of a tag with a `-` in its name as they are, so a handler there names its event itself.
import { component } from "velvet/web";
import type { Attributes, UiElement, UiMouseEvent } from "velvet/web";

declare module "velvet/web/jsx-runtime" {
  interface IntrinsicElements {
    "my-map": Attributes<UiElement> & { zoom?: number; place: string; children?: string };
  }
}

export const Map = component(
  () => () => (
    <my-map
      zoom={3}
      place="Lund"
      class="big"
      onClick={(e: UiMouseEvent<UiElement>) => e.currentTarget.focus()}
    >
      here
    </my-map>
  ),
);
