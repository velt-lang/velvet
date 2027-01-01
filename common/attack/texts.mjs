// common: the texts that run.mjs puts into every place of a server's page: each sign that means something somewhere, at every place in a text
// where a reader of sixteen bytes at a time could lose it, and random rows of them.

/** Would set `bad` in the page if it ran. */
const RUNS = "bad=1";

/** What ends or begins something in HTML, in an attribute, in a script or in an address, and what a parser changes. */
export const SIGNS = [
  "<", ">", "\"", "'", "`", "&", "=", "/", "\\", "</", "<!", "<?", "<a ", "-->", "--!>", "<!--", "<![CDATA[", "]]>",
  `<script>${RUNS}</script>`, `<img src=x onerror=${RUNS}>`, `<svg onload=${RUNS}>`, `" autofocus onfocus="${RUNS}`, `' autofocus onfocus='${RUNS}`,
  ` autofocus onfocus=${RUNS} `, "</script>", "</title>", "</textarea>", "</pre>", "</option>", "</select>", "</template>", "</svg>", "</style>", "</p>",
  "&amp;", "&lt;", "&#60;", "&#x3c", "&quot", "&#13;", "&colon;", "\r", "\n", "\r\n", "\t", "\f", "\u000b", "\u0000", " ", "\u00a0", "\u0085",
  "\u2028", "\u2029", "\ufeff", "\ud800", "\udc00", "\u007f", "\u0001", "\u001f", "é", "€", "😀", "{", "}", ";", ":", "(", ")", "[", "]", "url(", "/*", "*/", "!important",
  "javascript:", "JaVaScRiPt:", "java\tscript:", "jav\nascript:", "javascript\r:", "vbscript:", "data:text/html,", "data:image/png,", "http://x/", "//x/", "?a=1&b=2",
  "onclick", "ONLOAD", "on", "srcdoc", "SrcDoc", "href", "HREF", "xlink:href", "style", "id", "title", "class", "model", "key", "children", "html", "ref", "value",
  "__proto__", "constructor", "toString", "ui1", "uie2", "__ui", "getElementById", "createTreeWalker", "createRange", "querySelectorAll", "createElement",
  "currentScript", "activeElement", "addEventListener", "other", "\\u003c", "%3C", "#", "+", "a", "B", "0", "-", "_", "--x", "width", "color", "red", "1px",
];

/** Before a scheme: what a browser takes away there, and what it doesn't. */
const LEADS = ["", " ", "\t", "\n", "\r", "\f", "\u0001", "\u001f", "\u0000", "\u00a0", "\ufeff", "  \t\n"];
const SCHEMES = [
  "javascript:", "JAVASCRIPT:", "java\tscript:", "j\ra\tv\nascript:", "javascript\t:", "javascript\n\n\n\n\n\n\n\n\n\n\n\n:", "vbscript:", "data:text/html,", "DATA:,",
  "d\nata:x,", "javascript&colon;", "javascript&#58;", "java\u0000script:", "javascript :", "javascript", "java script:", "\\javascript:", "jjavascript:",
];

/** A generator of numbers below `n`, the same for the same seed. (Math.imul: a plain product is more than a number holds.) */
function random(seed) {
  return (n) => {
    seed = (seed + 0x6d2b79f5) | 0;
    let t = Math.imul(seed ^ (seed >>> 15), 1 | seed);
    t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
    return ((t ^ (t >>> 14)) >>> 0) % n;
  };
}

/** All the texts, each once; the first is harmless, and what the others are compared with. */
export function texts(seed, many) {
  const all = new Set(["x", ""]);
  for (const sign of SIGNS) {
    all.add(sign);
    all.add(sign + sign);
    // Before it as many bytes as put it at the end of sixteen, at the beginning of the next, and across both.
    for (const before of [0, 1, 2, 13, 14, 15, 16, 17, 30, 31, 32, 33]) {
      all.add(`${"a".repeat(before)}${sign}b`);
      all.add(`${"a".repeat(before)}${sign}`);
    }
    for (const fill of ["é", "€", "😀"]) {
      for (const before of [1, 3, 4, 5, 7, 8]) all.add(`${fill.repeat(before)}${sign}${fill}`);
    }
  }
  for (const lead of LEADS) for (const scheme of SCHEMES) all.add(`${lead}${scheme}${RUNS}`);
  const next = random(seed);
  for (let i = 0; i < many; i++) {
    let text = "";
    for (let k = 1 + next(8); k > 0; k--) text += SIGNS[next(SIGNS.length)];
    all.add(text);
  }
  return [...all];
}
