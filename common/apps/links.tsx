// Common app: addresses that others wrote. One that would run a script instead of leading somewhere is left out, however it is disguised: it is judged
// after what a browser itself takes away (white space and control characters before it, tabs and line ends anywhere, capitals).

import { component } from "velvet";

const BAD: string[] = [
  "javascript:window.bad=1",
  " JavaScript:window.bad=1",
  "\u0001javascript:window.bad=1",
  "java\nscr\tipt\r:window.bad=1",
  "vbscript:x",
  "data:text/html,<script>window.bad=1</script>",
];
const GOOD: string[] = ["/books", "https://example.org/?q=javascript:1", "mailto:a@example.org", "tel:+46", "#javascript:", "java script:x", "database:x", ""];
const PICTURE = "data:image/gif;base64,R0lGODlhAQABAAAAACwAAAAAAQABAAA=";

export const App = component(({ signal }) => {
  const now = signal("javascript:window.bad=1");
  return () => (
    <main>
      {BAD.map((x, i) => <a key={i} id={`bad-${i}`} href={x}>bad</a>)}
      {GOOD.map((x, i) => <a key={i} id={`good-${i}`} href={x}>good</a>)}
      <img id="picture" src={PICTURE} />
      <img id="script" src={now.value} />
      <iframe id="frame" src={now.value} />
      <object id="object" data={now.value} />
      <form id="form" action={now.value}>
        <button id="send" type="button" formaction={now.value}>Send</button>
      </form>
      <a id="turns" href={now.value}>turns</a>
      <button id="mend" onClick={() => { now.value = "#fine"; }}>Mend</button>
      <button id="break" onClick={() => { now.value = "data:text/html,x"; }}>Break</button>
    </main>
  );
});
