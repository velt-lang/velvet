// cabins: what a page does with the browser beside showing things. Nothing of it is there on a server: the page's script gives its own (page/acts.ts).

import { defineInjectable } from "velvet/core";

export interface Acts {
  /** Light where it was dark and the other way round, and it stays so. */
  turnLook(): void;
  /** Whether the element with this id is in sight is nobody's business but the reader's: it is scrolled to, calmly. */
  show(id: string): void;
}

export const acts = defineInjectable<Acts>(
  "acts",
  (): Acts => ({ turnLook: () => {}, show: (_) => {} }),
);
