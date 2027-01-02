// web: `html={trustedHtml(…)}`: a text that its author vouches for, as its tag's content, and only what `trustedHtml` made.

import { hydrate, Signal, trustedHtml, type TrustedHtml } from "velvet/core";
import { component } from "velvet/web/page";
import { html, same, settled, shown, test } from "./kit";

const POST = '<h2 class="t">Ünï</h2><p>a &amp; b<br>c</p><!-- kept -->';

/** A component that shows what went wrong in it. */
const saying = (render: () => unknown) => component(({ errorScope }) => {
  errorScope({ fallback: (e) => <i>{e.message}</i> });
  return render as () => never;
});

test("html is its tag's content, as the HTML it is, whatever stands beside it", async (root) => {
  const end = await shown(component(() => () => <main><p>before</p><article class="post" html={trustedHtml(POST)} title="a > b" /><p>after</p></main>), root);
  same(html(root), `<main><p>before</p><article class="post" title="a &gt; b">${POST}</article><p>after</p></main>`);
  same(root.querySelector("article > h2")!.textContent, "Ünï");
  end();
  same(html(root), "");
});

test("another text is written anew, the same text in another object isn't, and none leaves the tag empty", async (root) => {
  const body = new Signal<TrustedHtml | undefined>(trustedHtml("<b>one</b>"));
  const end = await shown(component(() => () => <article html={body.value} />), root);
  const b = root.querySelector("b");
  body.value = trustedHtml("<b>one</b>");
  await settled();
  same(root.querySelector("b") === b, true);
  body.value = trustedHtml("<b>two</b>");
  await settled();
  same([html(root), root.querySelector("b") === b], ["<article><b>two</b></article>", false]);
  body.value = undefined;
  await settled();
  same(html(root), "<article></article>");
  body.value = trustedHtml("3");
  await settled();
  same(html(root), "<article>3</article>");
  end();
});

test("what a server wrote is left as it stands at the takeover, also where a browser mended it; a later text is written anew", async (root) => {
  const body = new Signal(trustedHtml("<p>one<p>two<table><tr><td>x</td></tr></table>"));
  // (As a browser reads what the server wrote between the tags: it closes and adds what the text left out.)
  root.innerHTML = "<main><article><p>one<p>two<table><tr><td>x</td></tr></table></article><p>after</p></main>";
  const first = root.querySelector("article > p")!, mended = root.querySelector("article")!.innerHTML;
  (first as HTMLElement).dataset.seen = "1";
  same(mended === "<p>one<p>two<table><tr><td>x</td></tr></table>", false);
  hydrate(component(() => () => <main><article html={body.value} /><p>after</p></main>), root);
  await settled();
  same([root.querySelector("article > p") === first, first.getAttribute("data-seen"), root.querySelector("main > p")!.textContent], [true, "1", "after"]);
  // The same text once more, in another object: still nothing is written.
  body.value = trustedHtml("<p>one<p>two<table><tr><td>x</td></tr></table>");
  await settled();
  same(root.querySelector("article > p") === first, true);
  body.value = trustedHtml("<i>new</i>");
  await settled();
  same(root.querySelector("article")!.innerHTML, "<i>new</i>");
});

test("a script in it doesn't run when the page sets it", async (root) => {
  document.body.append(root);
  const end = await shown(component(() => () => <div html={trustedHtml("<script>window.ranFromHtml = 1</script><b>x</b>")} />), root);
  same([(window as { ranFromHtml?: number }).ranFromHtml, root.querySelector("script") !== null], [undefined, true]);
  end();
  root.remove();
});

test("only what trustedHtml made is HTML: a text, a number, and an object of the same fields as JSON brings one are refused", async (root) => {
  const sent: unknown = JSON.parse('{"text":"<img src=x onerror=a()>","#text":"<b>"}');
  for (const [value, word] of [["<img src=x onerror=a()>", "a string"], [7, "a number"], [true, "a boolean"], [sent, "another object"], [{ text: "<b>", into: null }, "another object"]] as const) {
    const end = await shown(saying(() => <article html={value as never} />), root);
    same(html(root), `<i>html: only what trustedHtml(…) made is written as HTML, and this is ${word}</i>`);
    end();
  }
});

test("the types take only what trustedHtml made, and only on a tag whose content is HTML", async (root) => {
  const body = trustedHtml("<b>x</b>"), text: string = "<b>x</b>";
  const end = await shown(saying(() => (
    <p>
      {/* @ts-expect-error a text is no TrustedHtml */}
      <span html={text} />
    </p>
  )), root);
  same(html(root), "<i>html: only what trustedHtml(…) made is written as HTML, and this is a string</i>");
  end();
  // @ts-expect-error a plain object of the same fields is none either
  const plain: TrustedHtml = { text: "<b>x</b>" };
  same(plain.text, "<b>x</b>");
  for (const [name, app] of [
    // @ts-expect-error no `html` on a tag without an end
    ["br", () => <p><br html={body} /></p>],
    // @ts-expect-error nor on a textarea
    ["textarea", () => <p><textarea html={body} /></p>],
    // @ts-expect-error nor on a script
    ["script", () => <p><script html={body} /></p>],
    // @ts-expect-error nor on a style
    ["style", () => <p><style html={body} /></p>],
    // @ts-expect-error nor on a title
    ["title", () => <p><title html={body} /></p>],
    // @ts-expect-error nor on a template
    ["template", () => <p><template html={body} /></p>],
    // @ts-expect-error nor on an img
    ["img", () => <p><img html={body} /></p>],
  ] as const) {
    const end = await shown(saying(app), root);
    same(html(root), `<i>html: a &lt;${name}&gt; can't have it: what is in one is no HTML for a browser, or it has no end</i>`);
    end();
  }
});

test("out of a spread it is the same: what trustedHtml made is HTML, a text is an attribute as any other, and it goes with its spread", async (root) => {
  const more = new Signal<Record<string, unknown>>({ html: trustedHtml("<b>one</b>"), title: "t" });
  const end = await shown(component(() => () => <article {...more.value} />), root);
  same(html(root), '<article title="t"><b>one</b></article>');
  const b = root.querySelector("b");
  more.value = { html: trustedHtml("<b>one</b>"), title: "u" };
  await settled();
  same([html(root), root.querySelector("b") === b], ['<article title="u"><b>one</b></article>', true]);
  more.value = { html: trustedHtml("<b>two</b>") };
  await settled();
  same(html(root), "<article><b>two</b></article>");
  more.value = { title: "v" };
  await settled();
  same(html(root), '<article title="v"></article>');
  more.value = { html: "<b>", title: "v" };
  await settled();
  same(html(root), '<article title="v" html="&lt;b&gt;"></article>');
  more.value = { html: trustedHtml("<b>three</b>") };
  await settled();
  same(html(root), "<article><b>three</b></article>");
  // Straight from a made one to a text: the content goes, and the text is the attribute.
  more.value = { html: "<b>" };
  await settled();
  same(html(root), '<article html="&lt;b&gt;"></article>');
  end();
});

test("an object out of a spread that trustedHtml didn't make is never HTML", async (root) => {
  const sent = JSON.parse('{"html":{"text":"<b>x</b>","into":true},"title":"t"}') as Record<string, unknown>;
  const end = await shown(component(() => () => <article {...sent} />), root);
  same(html(root), '<article title="t"></article>');
  end();
});

test("html beside a spread is the tag's own, and what a server wrote with a spread is left as it stands", async (root) => {
  const more = { title: "t" }, body = new Signal(trustedHtml("<b>x</b>"));
  const end = await shown(component(() => () => <article {...more} html={body.value} />), root);
  same(html(root), '<article title="t"><b>x</b></article>');
  end();
  root.innerHTML = '<article title="t"><b>x</b></article>';
  const b = root.querySelector("b");
  const all = new Signal<Record<string, unknown>>({ title: "t", html: trustedHtml("<b>x</b>") });
  hydrate(component(() => () => <article {...all.value} />), root);
  await settled();
  same(root.querySelector("b") === b, true);
  all.value = { title: "t", html: trustedHtml("<i>y</i>") };
  await settled();
  same(html(root), '<article title="t"><i>y</i></article>');
});

test("a tag out of a spread that can't have html refuses it", async (root) => {
  const end = await shown(saying(() => <p><textarea {...({ html: trustedHtml("x") } as object)} /></p>), root);
  same(html(root), "<i>html: a &lt;textarea&gt; can't have it: what is in one is no HTML for a browser, or it has no end</i>");
  end();
});

test("a tag with children takes no html out of its spread: the children stand, as on a server", async (root) => {
  const more = new Signal<Record<string, unknown>>({ html: trustedHtml("<b>raw</b>"), title: "t" });
  const end = await shown(component(() => () => <article {...more.value}><i>kid</i></article>), root);
  same(html(root), '<article title="t"><i>kid</i></article>');
  more.value = { html: trustedHtml("<b>other</b>") };
  await settled();
  same(html(root), "<article><i>kid</i></article>");
  // A text under that name too: beside children it is no attribute either, as on a server.
  more.value = { html: "<b>", title: "u" };
  await settled();
  same(html(root), '<article title="u"><i>kid</i></article>');
  end();
});

test("a select has none, on the tag or out of a spread: what is in it is its model's", async (root) => {
  const chosen = new Signal("a"), options = trustedHtml("<option>a</option><option>b</option>");
  for (const app of [
    // @ts-expect-error no `html` on a select
    () => <p><select model={chosen} html={options} /></p>,
    () => <p><select model={chosen} {...({ html: options } as object)} /></p>,
    () => <p><select {...({ html: options, model: chosen } as object)} /></p>,
  ]) {
    const end = await shown(saying(app), root);
    same(html(root), "<i>html: a &lt;select&gt; can't have it: what is in one is no HTML for a browser, or it has no end</i>");
    end();
  }
});

test("a line feed at the start of a pre stays, as a server's page shows it", async (root) => {
  const end = await shown(component(() => () => <pre html={trustedHtml("\n a\n")} />), root);
  same(root.querySelector("pre")!.textContent, "\n a\n");
  end();
  // (What the server writes for the same value, read by a browser.)
  root.innerHTML = "<pre>\n\n a\n</pre>";
  same(root.querySelector("pre")!.textContent, "\n a\n");
});

test("with a policy of Trusted Types on the page it says what is missing, in place of the browser's own error", async (root) => {
  // What a browser says under the rule, in a document of its own that has it, so that this one keeps none.
  const frame = document.createElement("iframe");
  frame.srcdoc = `<!doctype html><meta http-equiv="Content-Security-Policy" content="require-trusted-types-for 'script'"><body><div id="in"></div>`;
  document.body.append(frame);
  await new Promise((done) => frame.addEventListener("load", done, { once: true }));
  let real: unknown = null;
  try {
    frame.contentDocument!.querySelector("#in")!.innerHTML = "<b>x</b>";
  } catch (e) {
    real = e;
  }
  frame.remove();
  // (Each browser has words of its own for it.)
  same((real as Error | null)?.name, "TypeError");
  // The same refusal for this document's elements, for one render: a tag is made here before it stands in any document.
  const own = Object.getOwnPropertyDescriptor(Element.prototype, "innerHTML")!;
  Object.defineProperty(Element.prototype, "innerHTML", { ...own, set() { throw real; } });
  try {
    const end = await shown(saying(() => <article html={trustedHtml("<b>x</b>")} />), root);
    Object.defineProperty(Element.prototype, "innerHTML", own);
    const said = root.textContent!;
    same([said.startsWith("html: this page's policy of Trusted Types refuses a text as HTML, and no default policy of the page lets it through: make one, trustedTypes.createPolicy(\"default\", { createHTML: … })"), said.includes(String(real)), root.querySelector("b")], [true, true, null]);
    end();
  } finally {
    Object.defineProperty(Element.prototype, "innerHTML", own);
  }
});
