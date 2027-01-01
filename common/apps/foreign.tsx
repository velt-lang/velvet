// Common app: text that others wrote, in every place it can stand. It is shown as it is, and is never markup, script or another attribute.

import { component } from "velvet";
import { ask } from "./outside";

/** Ends an attribute of either kind, a tag, a comment and a script; is an entity already; and has signs of two, three and four bytes. */
export const EVIL = `"><script>window.bad=1</script><!--'--> &amp; </title></textarea> \u00e5\u20ac\u{1f600}`;

/** A parser makes a line feed of a `\r`, and drops a line feed that comes first in a `<pre>`. */
export const LINES = "\none\r\ntwo\rthree";

export const App = component(({ signal, useData }) => {
  const text = signal(EVIL);
  const link = signal("javascript:window.bad=2");
  const data = useData(() => "foreign", () => ask("foreign"), { late: true });
  const others: Record<string, string> = { title: "fine", "onclick=window.bad=3 x": "y" };
  return () => (
    <main>
      <p id="text">{text.value}</p>
      <p id="beside">
        before {text.value} after
      </p>
      <p id="title" title={text.value} class={`a ${text.value.length}`}>-</p>
      <input id="field" model={() => text.value} />
      <textarea id="area" model={() => text.value} />
      <a id="link" href={link.value}>link</a>
      <a id="good" href="/books?a=1&b=2">good</a>
      <p id="style" style={{ color: "red;} body { display:none", width: "10px" }}>-</p>
      <p id="spread" {...others}>-</p>
      <p id="data">{data.match({ pending: () => "", ready: (v) => v })}</p>
      <p id="lines" title={LINES}>{LINES}</p>
      <pre id="pre">{LINES}</pre>
      <button id="turn" onClick={() => { text.value = `</script>${text.value.length}`; }}>Turn</button>
    </main>
  );
});
