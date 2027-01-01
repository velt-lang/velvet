// web (internal): the page's code keeps the types that apps are checked with. Nothing here runs; `tsc` compares the two (tsconfig.json).

import type * as said from "../index";
import * as code from "../lib";

/** `Define` is for types alone. How a `Computed` and an `Injectable` are made isn't told to apps, who ask their context and `defineInjectable` for them. */
export const page: Omit<typeof said, "Define" | "Computed" | "Injectable"> = code;
export const computed = <T>(of: code.Computed<T>): said.Computed<T> => of;
export const injectable = <T>(of: code.Injectable<T>): said.Injectable<T> => of;
