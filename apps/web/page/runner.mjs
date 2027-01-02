// web: the smallest browser host: loads one Velt module and reports its output and end.

const canvas = document.querySelector("#velvet-canvas");
const output = document.querySelector("#output");
const lines = [];
const decoders = new Map([[1, new TextDecoder()], [2, new TextDecoder()]]);
const result = (globalThis.velvetWebTest = { lines, done: false, exit: null, error: null, canvas });

const MESSAGES = location.search === "?messages";
/** Messages between the halves that nobody has heard yet. */
let onTheWay = 0;
/** What a test did and what a browser did are heard on the other side before the next step, as without messages. */
const told = async () => {
  while (onTheWay > 0) await new Promise((go) => setTimeout(go));
};

// (Chromium gives the page this function. The others fetch what it was given: scripts/web/other-browsers.mjs.)
globalThis.velvetAct ??= (payload) => (globalThis.velvetCalls ??= []).push({ name: "velvetAct", payload });

// Each `act` of a test waits here for the runner's answer.
const acts = new Map();
let nextAct = 0;
result.answered = async ({ id, ok, value }) => {
  if (onTheWay > 0) await told();
  const { resolve, reject } = acts.get(id);
  acts.delete(id);
  if (ok) resolve(value);
  else reject(new Error(value));
};
const acted = async (method, params) => {
  if (onTheWay > 0) await told();
  return new Promise((resolve, reject) => {
    acts.set(++nextAct, { resolve, reject });
    velvetAct(JSON.stringify({ id: nextAct, method, params: JSON.parse(params) }));
  });
};

function say(text) {
  lines.push(text);
  output.textContent = lines.join("");
  sessionStorage.velvetSaid = output.textContent; // it outlives the page
}

function draw() {
  const context = canvas.getContext("2d", { alpha: false });
  canvas.width = Math.max(canvas.clientWidth, 8);
  canvas.height = Math.max(canvas.clientHeight, 8);
  context.fillStyle = "#f4f2ee";
  context.fillRect(0, 0, canvas.width, canvas.height);
}

/**
 * The ends between a module's two halves, as packages/wasm/src/page.mjs has them: a call. With `?messages` in the address each goes by the browser's
 * messages instead, as to a worker. And while `velvetWebTest.held` is a list, what the program tells the page waits in it, for the test to let go.
 */
function ends() {
  const [one, other] = [{ told: {} }, { told: {} }];
  const over = (to) => {
    if (!MESSAGES) return (what, ...given) => void to.told[what](...given);
    const { port1, port2 } = new MessageChannel();
    port2.onmessage = ({ data: [what, ...given] }) => {
      onTheWay--;
      to.told[what](...given);
    };
    return (...all) => ++onTheWay && port1.postMessage(all, all.filter((one) => one instanceof MessagePort));
  };
  const [toProgram, toPage] = [over(other), over(one)];
  one.tell = toProgram;
  other.tell = (...all) => void (result.held ? result.held.push(() => toPage(...all)) : toPage(...all));
  return [one, other];
}

draw();
if (MESSAGES) say("(The halves of each module speak by messages.)\n");
import("./velt_web.mjs").then(async ({ loadVelt, Deferred }) => {
  const gpuResponse = await fetch("./gpu.mjs");
  const gpuModule = gpuResponse.ok ? await import("./gpu.mjs") : null;
  let rt;
  const host = { canvas, home: new URL("./", import.meta.url).href, Deferred, memory: () => rt.memory, starts: [], surface: () => 0 };
  const [made, page] = [{}, { canvas }];
  // Only what the program calls is there, as on a page that `velt build --host` makes. (A program that can't be had says so further down.)
  const called = await fetch("./program.wasm").then((answer) => WebAssembly.compileStreaming(answer))
    .then((program) => new Set(WebAssembly.Module.imports(program).map(({ module }) => module)), () => null);
  for (const name of ["typing", "heard", "platform", "input", "hold", "pads", "text", "kept", "way", "files", "media", "mixer", "sound"]) {
    if (called && !called.has(`velvet:${name}`)) continue;
    const { default: make } = await import(`./${name}.mjs`);
    await make.ready?.(host);
    const [toProgram, toPage] = ends();
    made[`velvet:${name}`] = make(host, toPage, make.page?.(page, toProgram));
  }
  const gpu = gpuModule === null ? null : gpuModule.gpuHost(await gpuModule.openDevice(), () => rt.memory, { copied: true, canvas, free: () => host.free?.() });
  host.full = () => gpu?.full ?? false;
  result.host = host;
  rt = await loadVelt(fetch("./program.wasm").then((response) => {
    if (!response.ok) throw new Error(`no wasm: HTTP ${response.status}`);
    return response;
  }), {
    write(stream, bytes) {
      const text = (decoders.get(stream) ?? new TextDecoder()).decode(bytes, { stream: true });
      say(text);
      (stream === 2 ? console.error : console.log)(text);
    },
    imports: { "velvet:runner": { acted }, ...made, ...(gpu === null ? {} : { "velvet:gpu": gpu.imports }) },
  });
  for (const start of host.starts) start(rt);
  rt.enter(() => rt.exports.velt_start());
  return rt.done;
}).then((exit) => {
  result.exit = exit;
  result.done = true;
  say(`VELT_EXIT ${exit}\n`);
}).catch((error) => {
  result.error = `${error?.stack ?? error}`;
  result.done = true;
  say(`VELT_ERROR ${result.error}\n`);
  console.error(result.error);
});
