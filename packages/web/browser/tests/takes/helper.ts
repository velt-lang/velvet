// web (internal), a test's page: a file that is no component and loads through the context it is handed.

import type { AsyncState, Context } from "velvet/core";

export const books = (cx: Context<{}>): AsyncState<string[]> => cx.useData("books", async () => ["Kindred"]);
