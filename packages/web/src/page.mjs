// web: the entry of the page: gives the program what a browser has, and starts it. `velt build --host velvet-web` puts it beside the module
// (program.wasm), Velt's glue and the JavaScript of each package that the program uses (its `hostModules`), which take their part of `host`:
// velvet-platform's platform.mjs says what is in it. Whatever goes wrong, the page says so in a sentence, and the console says why.

import { Deferred, loadVelt } from "./velt_web.mjs";
import { modules } from "./velt_modules.mjs";

const NO_START = "This app couldn't start. Load the page again; if that doesn't help, try another browser.";
const FAULT = "This app has stopped because of a fault. Load the page again to start it anew.";
const ENDED = "This app has ended. Load the page again to start it anew.";

const canvas = document.querySelector("#app");
const says = document.querySelector("#says");

/** In place of the app. */
function say(sentence) {
  canvas.hidden = true;
  says.hidden = false;
  says.textContent = sentence;
}

async function start() {
  let rt = null;
  // (`velvetHost`: what a test wants to be otherwise.)
  const host = { canvas, Deferred, memory: () => rt.memory, starts: [], surface: () => 0, ...globalThis.velvetHost };
  const code = fetch("./program.wasm");
  code.catch(() => {}); // told below
  const imports = {};
  for (const [name, make] of Object.entries(modules)) {
    // A module may have to ask the browser for something before the program begins, as nothing in it can wait.
    await make.ready?.(host);
    imports[name] = make(host);
  }
  const answer = await code;
  if (!answer.ok) throw new Error(`program.wasm: HTTP ${answer.status}`);
  rt = await loadVelt(answer, { imports });
  for (const begin of host.starts) begin(rt);
  says.hidden = true;
  rt.enter(() => rt.exports.velt_start());
  return rt;
}

start().then(
  (rt) => rt.done.then(
    (exit) => say(exit === 0 ? ENDED : FAULT),
    (error) => {
      console.error(error);
      say(FAULT);
    },
  ),
  (error) => {
    console.error(error);
    say(error.plain ?? NO_START);
  },
);
