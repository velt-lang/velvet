// common: one text of somebody else in every place of a server's page where a text can stand. (main.velt writes it; run.mjs says what a browser
// has to make of each place.) An element's id is the name of its place.

import { component } from "velvet/web/ssr";

/** What the page's script is handed. */
type Parcel = { text: string; list: string[]; named: Record<string, string> };

const Head = component<{ text: string; nonce: string }>(({ props, response, out }) => {
  // (With a nonce the page is read under a policy that lets only scripts with it run: main.velt.)
  if (props.nonce !== "") {
    response.nonce = props.nonce;
  }
  // (What code without an `out` hands to the page's script: under a key and as a text that are somebody else's.)
  out.last.carry(props.text, props.text);
  response.title = props.text;
  response.meta("description", props.text);
  response.meta(props.text, "named");
  return () => <p id="head">-</p>;
});

const Texts = component<{ text: string }>(({ props }) => () => (
  <section id="texts">
    <p id="text">{props.text}</p>
    <p id="beside">
      before {props.text} after
    </p>
    <p id="twice">
      {props.text}
      {props.text}
    </p>
    <pre id="pre">{props.text}</pre>
    <textarea id="within">{props.text}</textarea>
    <ul id="list">
      {[props.text, props.text].map((t) => <li>{t}</li>)}
    </ul>
    <svg id="picture" viewBox="0 0 1 1">
      <title>{props.text}</title>
      <text id="drawn">{props.text}</text>
    </svg>
  </section>
));

const Attributes = component<{ text: string }>(({ props }) => {
  // (Written in the object: given to it afterwards, `__proto__` would be no name of its own.)
  const others: Record<string, string> = { title: "fine", [props.text]: "named" };
  const values: Record<string, string> = { title: props.text, lang: props.text, href: props.text };
  // (HTML takes capitals for small letters.)
  const loud: Record<string, string> = { HREF: props.text };
  return () => (
    <section id="attributes">
      <p id="title" title={props.text} class={props.text} data-x={props.text} aria-label={props.text}>-</p>
      <p id="after" title="fine" lang={props.text}>-</p>
      <a id="link" href={props.text}>link</a>
      <img id="image" src={props.text} alt={props.text} />
      <form id="form" action={props.text}>
        <button id="sends" formaction={props.text}>send</button>
      </form>
      <p id="style" style={{ top: "1px", color: props.text, height: "3px" }}>-</p>
      <p id="property" style={{ top: "1px", [props.text]: "2px", height: "3px" }}>-</p>
      <div id="spread">
        <p {...others}>-</p>
      </div>
      <a id="values" {...values}>-</a>
      <a id="loud" {...loud}>-</a>
    </section>
  );
});

const Fields = component<{ text: string }>(({ props, signal }) => {
  const text = signal(props.text);
  const several = signal([props.text, "b"]);
  return () => (
    <section id="fields">
      <input id="field" model={text} />
      <input id="called" name={props.text} placeholder={props.text} model={text} />
      <textarea id="area" model={text} />
      <input id="radio" type="radio" value={props.text} model={text} />
      <input id="other" type="radio" value="other" model={text} />
      <input id="box" type="checkbox" value={props.text} model={several} />
      <select id="choice" model={text}>
        <option id="valued" value={props.text}>valued</option>
        <option id="plain" value="other">{props.text}</option>
        <optgroup id="group" label={props.text}>
          <option id="grouped" value="grouped">grouped</option>
        </optgroup>
      </select>
      <select id="texts-for-values" model={text}>
        <option id="first" value="zzz first">first</option>
        <option id="bare">{props.text}</option>
      </select>
    </section>
  );
});

const Needed = component<{ text: string }>(({ props, useData }) => {
  const data = useData(
    () => ["needed", props.text],
    async (): Promise<Parcel> => ({
      text: props.text,
      list: [props.text, props.text],
      named: { [props.text]: props.text },
    }),
  );
  return () => <p id="needed">{data.match({ pending: () => "", ready: (v) => v.text })}</p>;
});

const Late = component<{ text: string }>(({ props, useData }) => {
  const data = useData(
    () => ["late", props.text],
    async (): Promise<string> => {
      await sleep(1);
      return props.text;
    },
    { late: true },
  );
  return () => <p id="late">{data.match({ pending: () => "", ready: (v) => v })}</p>;
});

const Fails = component<{ text: string }>(({ props, useData, errorScope }) => {
  errorScope({ fallback: (e) => <p id="failed">{e.message}</p> });
  const data = useData(
    () => ["fails", props.text],
    async (): Promise<string> => {
      await sleep(1);
      throw new Error(props.text);
    },
    { late: true },
  );
  return () => <p id="fails">{data.match({ pending: () => "", ready: (v) => v })}</p>;
});

/**
 * An id and a form's name of somebody else, as a heading's anchor is: a browser finds such an element by that name on the window, and a form or a
 * picture by it on the document, before what these have themselves. (Last in the page, so that every other place is still found by its id.)
 */
const Anchors = component<{ text: string }>(({ props }) => () => (
  <div id="anchors">
    <h2 id={props.text}>-</h2>
    <form name={props.text} />
  </div>
));

/**
 * A style and a script whose tags have a spread, so that the server writes their children by the tags' own rule: the text whole, the text in two pieces, and
 * in a script that runs, where a worked-out text is left out.
 */
const Raw = component<{ text: string }>(({ props }) => {
  const none: Record<string, string> = {};
  const half = Math.floor(props.text.length / 2);
  return () => (
    <>
      <style {...none}>{props.text}</style>
      <style {...none}>
        {props.text.slice(0, half)}
        {props.text.slice(half)}
      </style>
      <script {...none}>{props.text}</script>
    </>
  );
});

/** Once as they are, and once inside a picture that a parent wrote: there a browser reads a style as markup. */
const Raws = component<{ text: string }>(({ props }) => () => (
  <div id="raws">
    <Raw text={props.text} />
    <svg viewBox="0 0 1 1">
      <Raw text={props.text} />
    </svg>
  </div>
));

export const Places = component<{ text: string; nonce: string }>(({ props }) => () => (
  <main id="places">
    <Head text={props.text} nonce={props.nonce} />
    <Texts text={props.text} />
    <Attributes text={props.text} />
    <Fields text={props.text} />
    <Needed text={props.text} />
    <Late text={props.text} />
    <Fails text={props.text} />
    <p id="last">last</p>
    <Raws text={props.text} />
    <Anchors text={props.text} />
  </main>
));
