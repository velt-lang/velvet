// web: what a development build says about `html`. (Built with `__DEV__` true: run.mjs.)

import { component } from "velvet/web/page";
import { html, same, shown, test } from "./kit";

test("development: an object out of a spread that trustedHtml didn't make is an error, where a page for readers writes nothing", async (root) => {
  const sent = JSON.parse('{"html":{"text":"<b>x</b>"},"title":"t"}') as Record<string, unknown>;
  const end = await shown(component(({ errorScope }) => {
    errorScope({ fallback: (e) => <i>{e.message}</i> });
    return () => <article {...sent} />;
  }), root);
  same(html(root), "<i>html: only what trustedHtml(…) made is written as HTML, and this is another object</i>");
  end();
});
