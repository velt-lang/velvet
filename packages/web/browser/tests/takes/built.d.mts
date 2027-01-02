// web (internal), a test's page: the types of built.mjs, for tsc.

import type { AsyncState, Context } from "velvet/core";

export declare const shelf: (cx: Context<{}>) => AsyncState<string[]>;
