// cabins: where the page's script begins. It makes alive what the server wrote: the same components, over the elements that stand there.

import { start } from "velvet/web/page";
import { App } from "../src/table.tsx";
import { browser } from "./acts";

const root = document.getElementById("app");
if (root !== null) {
  start(App, root, { browser });
}
