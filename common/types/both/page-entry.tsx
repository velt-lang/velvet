/** @jsxImportSource velvet/web/page */
// For both checkers. A page's entry: what a server wrote in the page's element is taken over, and an empty one is filled. The app is a component without
// props, one for a page alone or one for a page and a server.
import { hydrate, mount } from "velvet/web/page";
import { Page } from "./page-source";
import { Whole } from "./small";

const root = document.getElementById("app");
if (root !== null) {
  if (root.firstChild !== null) {
    hydrate(Page, root);
  } else {
    const end: () => void = mount(Page, root);
    document.addEventListener("pagehide", end);
  }
}
const beside = document.getElementById("beside");
if (beside !== null) {
  hydrate(Whole, beside);
}
