// velvet/router: what is asked before a page is shown, and what it answers.

import type { StoreContext } from "velvet/core";
import type { Place } from "./route";

/** What a guard answers: null, go on; another place, there instead; "missing", as if there were no such page. */
export type Answer = Place | "missing" | null;
/** `to`: where it goes. `stores`: `inject` finds the app's stores, on a server this request's and no other's, also after an `await`. */
export type Guard<T> = (to: T, stores: StoreContext) => Answer | Promise<Answer>;

/** How a change came about. "start": the first page. */
export type Way = "start" | "push" | "replace" | "back" | "forward";
export type Move = { readonly to: Place; readonly from: Place | null; readonly way: Way };
