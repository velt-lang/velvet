// web: what the page shows while an app's program comes (app-test.mjs, for a folder that scripts/web-app.sh made of any app): from servers that
// compress, that don't, and that break off; and from the one that we have ourselves, which compresses.
import { gzipSync } from "node:zlib";

const PIECES = 8;
const wait = (ms) => new Promise((resolve) => setTimeout(resolve, ms));
let way = "plain";
let packed;

/** The program in eight pieces, one after the other. */
export function odd(path, body, _, response) {
  if (way === "ours" || !path.endsWith("/program.wasm")) return false;
  const headers = { "content-type": "application/wasm", "cache-control": "no-store" };
  const sent = way === "gzip" ? (packed ??= gzipSync(body, { level: 1 })) : body;
  if (way === "gzip") headers["content-encoding"] = "gzip";
  response.writeHead(200, { ...headers, "content-length": sent.length });
  const step = Math.ceil(sent.length / PIECES);
  (async () => {
    for (let i = 0; i < PIECES; i++) {
      if (way === "broken" && i === PIECES / 2) return void response.destroy();
      response.write(sent.subarray(i * step, (i + 1) * step));
      await wait(100);
    }
    response.end();
  })();
  return true;
}

/** Runs in the page before its own code: keeps each state of the bar, and whether the words were there still when the program took the canvas. */
function watch() {
  globalThis.bar = [];
  const note = () => {
    const at = document.querySelector("#loaded");
    if (at?.hasAttribute("value")) bar.push(at.value);
  };
  new MutationObserver(note).observe(document, { subtree: true, childList: true, attributes: true, attributeFilter: ["value"] });
  const get = HTMLCanvasElement.prototype.getContext;
  HTMLCanvasElement.prototype.getContext = function (...all) {
    if (this.id === "app") globalThis.words ??= !document.querySelector("#says").hidden;
    return get.apply(this, all);
  };
}

export default async function loading(hand) {
  const { tab } = hand;
  for (way of ["plain", "gzip"]) {
    await hand.open(`(${watch})();`);
    await hand.started();
    const bar = await tab.evaluate("bar");
    if (way === "plain") await hand.keep("loaded");
    const said = `${way}: ${bar.length} steps, ${bar.slice(0, 3).map((v) => v.toFixed(2)).join(" ")} … ${bar.at(-1)}`;
    hand.check(`the bar goes on and never back, ${said}`, bar.length >= PIECES / 2 && bar.every((v, i) => i === 0 || v >= bar[i - 1]));
    hand.check("it is full at the end, and not before", bar.at(-1) === 1 && bar[bar.length >> 1] < 0.9);
    hand.check("the words stay until the first picture, and go then", await tab.evaluate("words && document.querySelector('#says').hidden && !document.querySelector('#loaded')"));
  }
  way = "ours";
  await hand.open(`(${watch})();`);
  await hand.started();
  const [come, is] = await tab.evaluate(`(() => { const p = performance.getEntriesByType("resource").find((r) => r.name.endsWith("/program.wasm")); return [p.encodedBodySize, p.decodedBodySize]; })()`);
  hand.check(`our own server sends the program smaller: ${come} bytes of ${is}`, come > 0 && come < is / 2);
  hand.check("and the bar is full at the end with it", await tab.evaluate("bar.at(-1) === 1"));
  way = "broken";
  await hand.open(`(${watch})();`);
  const broken = await hand.says();
  hand.check(`a program that breaks off: ${broken}`, broken.startsWith("This app couldn't start.") && await tab.evaluate("!document.querySelector('#loaded')"));
}
