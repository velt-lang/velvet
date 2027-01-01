/** @jsxImportSource velvet/web/page */
// web: a file that names its JSX source, as one that is a page's alone does: it is made into a script as any other.

import { component } from "velvet/web/page";
import { html, same, shown, test } from "./kit";

const Root = component(({ root }) => () => <b title="t">{root.tagName}</b>);

test("a component that wants the page is a tag in a file whose JSX source is the page's own", async (root) => {
  const end = await shown(component(() => () => <><Root /><i>x</i></>), root);
  same(html(root), `<b title="t">${root.tagName}</b><i>x</i>`);
  end();
});
