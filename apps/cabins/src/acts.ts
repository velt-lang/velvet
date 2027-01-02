// cabins: what a page does with the browser beside showing things. Nothing of it is there on a server: the page's script gives its own (page/acts.ts).

import { defineInjectable } from "velvet/core";
import type { Move } from "velvet/router";

export interface Acts {
  /** Light where it was dark and the other way round, and it stays so. */
  turnLook(): void;
  /** The element with this id comes into sight, calmly. */
  show(id: string): void;
  /** In a row of pictures that stops at each: goes to that one, and which one is there. */
  slideTo(id: string, n: number): void;
  slideOf(id: string): number;
  /** Around a change of pages: a cabin's picture grows from its card, where the browser can do that and nobody wants less motion. */
  changes(show: () => void, move: Move): void;
}

export const acts = defineInjectable<Acts>(
  "acts",
  (): Acts => ({
    turnLook: () => {},
    show: (_) => {},
    slideTo: (_id, _n) => {},
    slideOf: (_) => 0,
    changes: (show, _) => show(),
  }),
);
