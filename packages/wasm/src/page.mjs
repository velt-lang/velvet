// wasm: the entry of the page: gives the program what a browser has, and starts it. `velt build --host velvet/wasm` puts it beside the module
// (program.wasm), Velt's glue and the JavaScript of each package that the program uses (its `hostModules`), which take their part of `host`:
// velvet/platform's platform.mjs says what is in it. Whatever goes wrong, the page says so in a sentence, and the console says why.

import { Deferred, loadVelt } from "./velt_web.mjs";
import { modules } from "./velt_modules.mjs";

const NO_START = "This app couldn't start. Load the page again; if that doesn't help, try another browser.";
const FAULT = "This app has stopped because of a fault. Load the page again to start it anew.";
const ENDED = "This app has ended. Load the page again to start it anew.";

/** The size of program.wasm, unpacked, which the packer puts here (or scripts/web/page-folder.mjs); 0: not known. */
const SIZE = 0;

/** The folder with all that belongs to this build. It need not be the page's own, and the page's address changes as an app goes on. */
const home = new URL("./", import.meta.url).href;

const canvas = document.querySelector("#app");
const says = document.querySelector("#says");
/** How much of the program has come. (An older index.html has no such bar.) */
const loaded = document.querySelector("#loaded");

/** In place of the app. */
function say(sentence) {
  loaded?.remove();
  canvas.hidden = true;
  says.hidden = false;
  says.textContent = sentence;
}

/**
 * `answer`, compiled while it comes, and the bar goes along. A server that compresses tells the packed size, but gives a page the unpacked bytes:
 * then only `SIZE` tells how many there will be, and without it the bar shows that something goes on, not how far it is.
 */
function compiled(answer) {
  const packed = answer.headers.has("content-encoding");
  const all = SIZE || (packed ? 0 : Number(answer.headers.get("content-length")));
  let come = 0;
  const count = async (pieces) => {
    for (let next = await pieces.read(); !next.done; next = await pieces.read()) {
      come += next.value.length;
      if (loaded && all > 0) loaded.value = Math.min(come / all, 1);
    }
  };
  count(answer.clone().body.getReader()).catch(() => {}); // what breaks off is told by the other
  // The network's own answer, as a browser keeps the compiled program by that, for the next visit. (It takes no other type.)
  const typed = answer.headers.get("content-type") === "application/wasm";
  return WebAssembly.compileStreaming(typed ? answer : new Response(answer.body, { headers: { "content-type": "application/wasm" } }));
}

/**
 * The ends between the two halves of a module, the page's and the program's (velvet/platform's platform.mjs says what they are). Both are on this page:
 * so what one tells the other is a call, in the browser's own event.
 */
function ends() {
  const [one, other] = [{ told: {} }, { told: {} }];
  one.tell = (what, ...given) => void other.told[what](...given);
  other.tell = (what, ...given) => void one.told[what](...given);
  return [one, other];
}

/** What the program's modules share: see velvet/platform's platform.mjs. */
let host = {};

async function start() {
  let rt = null;
  // The page's words stay until there is something to see.
  const drawn = () => {
    loaded?.remove();
    says.hidden = true;
    host.drawn = () => {};
  };
  // (`velvetHost`: what a test wants to be otherwise.)
  host = { canvas, home, Deferred, memory: () => rt.memory, starts: [], surface: () => 0, drawn, ...globalThis.velvetHost };
  const code = fetch(`${home}program.wasm`).then((answer) => {
    if (!answer.ok) throw new Error(`program.wasm: HTTP ${answer.status}`);
    return compiled(answer);
  });
  code.catch(() => {}); // told below
  const [imports, page] = [{}, { canvas }];
  for (const [name, make] of Object.entries(modules)) {
    // A module may have to ask the browser for something before the program begins, as nothing in it can wait.
    await make.ready?.(host);
    const [toProgram, toPage] = ends();
    imports[name] = make(host, toPage, make.page?.(page, toProgram));
  }
  rt = await loadVelt(await code, { imports });
  for (const begin of host.starts) begin(rt);
  if (!("velvet:gpu" in modules)) drawn();
  rt.enter(() => rt.exports.velt_start());
  return rt;
}

start().then(
  (rt) => rt.done.then(
    (exit) => say(exit === 0 ? ENDED : host.fault?.() ?? FAULT),
    (error) => {
      console.error(error);
      say(host.fault?.() ?? FAULT);
    },
  ),
  (error) => {
    console.error(error);
    say(error.plain ?? NO_START);
  },
);
