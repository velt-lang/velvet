// velvet/web: what a page that loads asks the document: whether the server's answer still comes, its end, and a late part's template. A file that writes
// `useData` takes this in (transform.mjs), and with it data.ts, the core's half; a page that loads nothing has neither in its script.

import "velvet/core/page/data";
import { gone } from "./late";
import { target } from "velvet/core/page/part";

target.loading = () => document.readyState === "loading";
// (`ended` is told of an end that is still to come: in a script that is loaded after the document was read it never runs, and nobody may lean on it
// then. `awaited` asks `loading` first, so nobody waits for the answer in such a one.)
target.heard = (ended) => {
  document.addEventListener("DOMContentLoaded", ended);
  return gone;
};
