// Common app: attributes out of a spread and styles, as they come, change and go. What a spread has may be anybody's: a name whose text a browser would run is
// left out, in capitals too. What stands after a spread wins over it, what stands before doesn't. A value of a style that isn't closed is left out, though a browser would close it by itself.
// What begins with `aria-` is read aloud by its text: a truth is "true" or "false" there, and the bare name would be read as false.

import { component } from "velvet";

type Any = Record<string, string | number | boolean>;
const first: Any = { title: "one", hidden: true, onclick: "window.bad=1", ONMOUSEDOWN: "window.bad=2", srcdoc: "<script>parent.bad=3</script>", HREF: "javascript:window.bad=4", "data-n": 1, "a b": 1, "c>": 1 };
const second: Any = { title: "two", HREF: "/books", OnClick: "window.bad=5" };

const none: Any = {};
/** What an input is comes out of a spread: its `model` has to know it. */
const box: Any = { type: "checkbox" };
const radio: Any = { type: "radio", value: "a" };

/** A property that is a part of another, before and after one of them has changed. */
const parts: Record<string, string>[][] = [
  [{ padding: "1px", paddingLeft: "9px" }, { padding: "3px", paddingLeft: "9px" }],
  [{ padding: "1px", paddingLeft: "9px" }, { paddingLeft: "9px" }],
  [{ padding: "1px", paddingLeft: "9px" }, { padding: "1px" }],
  [{ borderColor: "red" }, { border: "1px solid blue", borderColor: "red" }],
  [{ color: "red" }, { color: "blue ! IMPORTANT " }],
];

/** Hands on all that it is given. */
const Handed = component<{ title: string; lang: string }>(({ props }) => () => <i id="handed" {...props}>handed</i>);

export const App = component(({ signal }) => {
  const turn = signal(0);
  const styles = (): Record<string, string | number>[] => [
    { color: "red", paddingLeft: "1px", "--gapX": "2px", "--gap-x": "3px" },
    { color: "blue !important", "--gapX": "4px", opacity: 0.5 },
    { color: "no colour", "--gapX": "1px;} body { display:none", "--gap-x": "{a}", width: "calc(1px", background: "url(a.png" },
  ];
  const ticked = signal(true);
  const chosen = signal("b");
  return () => (
    <main>
      <input id="ticked" {...box} model={ticked} />
      <input id="chosen" model={chosen} {...radio} />
      <input id="given" {...{ title: "given", model: chosen }} />
      <i id="seen">{String(ticked.value)} {chosen.value}</i>
      <a id="spread" {...(turn.value === 0 ? first : second)}>spread</a>
      <a id="after" {...(turn.value === 0 ? first : second)} title="mine" lang={turn.value === 0 ? "en" : "sv"}>after</a>
      <a id="before" title="mine" {...(turn.value === 2 ? none : second)}>before</a>
      <i id="said" aria-hidden={true} aria-busy={turn.value === 0} aria-pressed={false}>said</i>
      <i id="more" {...{ "aria-expanded": turn.value > 0, "ARIA-Live": true }} aria-atomic>more</i>
      <Handed title={`turn ${turn.value}`} lang="en" />
      <p id="style" style={styles()[turn.value]}>style</p>
      {parts.map((two, i) => <b key={i} id={`part-${i}`} style={two[turn.value > 0 ? 1 : 0]}>part</b>)}
      <button id="turn" onClick={() => { turn.value += 1; }}>Turn</button>
    </main>
  );
});
