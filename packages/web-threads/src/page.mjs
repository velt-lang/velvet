// web-threads: the entry of the page of an app whose program runs in workers, so that it may use several cores and a busy program holds up nothing.
// It does what velvet-web's page.mjs does, from both sides of the program's worker: this file is loaded by the page, and once more there, where its
// default export gives the program its host functions. The page keeps its half of each module (velvet-platform's platform.mjs says what that is), and
// the two speak by messages. Without the two headers for a page of several threads all runs in that one worker.

import { Deferred } from "./velt_web.mjs";
import { modules } from "./velt_modules.mjs";

const NO_START = "This app couldn't start. Load the page again; if that doesn't help, try another browser.";
const FAULT = "This app has stopped because of a fault. Load the page again to start it anew.";
const ENDED = "This app has ended. Load the page again to start it anew.";

/** The size of program.wasm, unpacked, which scripts/web/page-folder.mjs puts here; 0: not known. */
const SIZE = 0;

/**
 * The ends of the ways between two halves, by the module's name: `tell(what, ...given)` calls that function of the other's `told`. All go by one port,
 * so what is told is heard in the order in which it was told. `listen`: all are there; what was told before waits until then.
 */
function over(port) {
  const ends = new Map();
  const listen = () => (port.onmessage = ({ data: [name, what, ...given] }) => ends.get(name).told[what](...given));
  const end = (name) => {
    const it = { told: {}, tell: (...all) => port.postMessage([name, ...all], all.filter((one) => one instanceof MessagePort)) };
    ends.set(name, it);
    return it;
  };
  return { end, listen };
}

// Beside the program.

/** Gives the program's host functions, by module. `running`: the program, once there is one, before it begins. */
export default async function hosts({ canvas, port, starts, more }, running) {
  const { end, listen } = over(port);
  let rt = null;
  const page = end("page");
  const host = { canvas, Deferred, memory: () => rt.memory, starts: [], surface: () => 0, drawn: () => {
    page.tell("drawn");
    host.drawn = () => {};
  }, ...more };
  const imports = {};
  try {
    for (const [name, make] of Object.entries(modules)) {
      await make.ready?.(host);
      imports[name] = make(host, end(name), starts[name]);
    }
  } catch (error) {
    if (error.plain) page.tell("plain", error.plain); // (an error's own fields don't come over)
    throw error;
  }
  listen();
  running.then((program) => {
    rt = program;
    for (const begin of host.starts) begin(rt);
    if (!("velvet:gpu" in modules)) host.drawn();
  });
  return imports;
}

// The page.

function open() {
  const canvas = document.querySelector("#app");
  const says = document.querySelector("#says");
  const loaded = document.querySelector("#loaded");

  /** In place of the app. */
  const say = (sentence) => {
    loaded?.remove();
    canvas.hidden = true;
    says.hidden = false;
    says.textContent = sentence;
  };

  /** `answer`, compiled while it comes, and the bar goes along (as in velvet-web's page.mjs, which says why). */
  const compiled = (answer) => {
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
    const typed = answer.headers.get("content-type") === "application/wasm";
    return WebAssembly.compileStreaming(typed ? answer : new Response(answer.body, { headers: { "content-type": "application/wasm" } }));
  };

  let [plain, began] = [null, false];
  const start = async () => {
    const code = fetch("./program.wasm").then((answer) => {
      if (!answer.ok) throw new Error(`program.wasm: HTTP ${answer.status}`);
      return compiled(answer);
    });
    code.catch(() => {}); // told below
    const [starts, page, { port1, port2 }] = [{}, { canvas }, new MessageChannel()];
    const { end, listen } = over(port1);
    end("page").told = {
      drawn() {
        began = true;
        loaded?.remove();
        says.hidden = true;
      },
      plain: (sentence) => void (plain = sentence),
    };
    for (const [name, make] of Object.entries(modules)) starts[name] = make.page?.(page, end(name));
    listen();
    const offscreen = canvas.transferControlToOffscreen();
    const { runVelt } = await import("./velt_threads.mjs");
    // (`velvetHost`: what a test wants to be otherwise.)
    return await runVelt(await code, {
      host: import.meta.url,
      data: { canvas: offscreen, port: port2, starts, more: globalThis.velvetHost },
      transfer: [offscreen, port2],
    });
  };

  start().then((exit) => say(exit === 0 ? ENDED : FAULT), (error) => {
    console.error(error);
    say(plain ?? (began ? FAULT : NO_START));
  });
}

if (globalThis.document) open();
