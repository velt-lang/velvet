// Common app: HTML that its author vouches for, as a tag's content. It is the same on a server and in a page, and is written anew when it is another.

import { component, trustedHtml } from "velvet";

const ONE = "<h2 id=\"head\">One</h2><p>a <b>bold</b> word &amp; more</p>";
const TWO = "<p>Two</p><ul><li>x</li></ul>";

export const App = component(({ signal }) => {
  const other = signal(false);
  const n = signal(0);
  return () => (
    <main>
      <button id="next" onClick={() => { other.value = !other.value; }}>Other</button>
      <button id="more" onClick={() => { n.value += 1; }}>More</button>
      <article id="post" html={trustedHtml(other.value ? TWO : ONE)} />
      <p id="count">{n.value}</p>
    </main>
  );
});
