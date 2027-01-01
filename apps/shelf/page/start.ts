// shelf: where the page's script begins. It makes alive what the server wrote: the same components, over the elements that stand there. The shelf's page is
// told what it was written with; signing in was written with nothing.

import { start } from "velvet/web/page";
import { ShelfPage, SignInPage } from "../src/pages.tsx";

interface WrittenWith {
  who: string;
  filter: string;
  year: number;
}

/** The server carries it under this name (`WRITTEN_WITH` in server/site.velt). */
const carried =
  (globalThis as { __ui?: { carried?: Record<string, string> } }).__ui?.carried?.["shelf/page"];
const root = document.getElementById("app");
if (root !== null) {
  if (carried === undefined) {
    start(SignInPage, root);
  } else {
    const written: WrittenWith = JSON.parse(carried);
    start(ShelfPage, root, { ...written });
  }
}
