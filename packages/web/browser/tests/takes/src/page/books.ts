// web (internal), a test's page: as helper.ts, in a folder that is called as a package's half for a page is: it is the app's own, and what it writes counts.

import type { AsyncState, Context } from "velvet/core";

export const books = (cx: Context<{}>): AsyncState<string[]> => cx.useData("books", async () => ["Kindred"]);
