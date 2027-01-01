// web: what a development build says when the page leaves an address out of a tag. (Built with `__DEV__` true: run.mjs.)

import { Signal } from "velvet/core";
import { component } from "velvet/web/page";
import { html, same, settled, shown, test } from "./kit";

test("development: an address that is left out is said once, with its tag and the reason, and never the address", async (root) => {
  const said: string[] = [], warn = console.warn;
  console.warn = (...all: unknown[]) => void said.push(all.join(" "));
  const to = new Signal("javascript:secret()"), picture = "data:image/png;base64,AA";
  const end = await shown(component(() => () => (
    <main>
      <a href={to.value}>one</a>
      <a href={to.value}>two</a>
      <form action={picture} />
      <img src={picture} alt="" />
      <a href="/books">kept</a>
    </main>
  )), root);
  same(html(root), '<main><a>one</a><a>two</a><form></form><img alt="" src="data:image/png;base64,AA"><a href="/books">kept</a></main>');
  to.value = " JAVASCRIPT:other()";
  await settled();
  to.value = "/there";
  await settled();
  console.warn = warn;
  same(said, [
    "velvet/web: <a href> was left out: an address that would run a script",
    "velvet/web: <form action> was left out: a data: address, which only an img may have",
  ]);
  same(root.querySelector("a")!.getAttribute("href"), "/there");
  end();
});
