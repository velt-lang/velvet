// web: the smallest browser host: loads one Velt module and reports its output and end.

const canvas = document.querySelector("#velvet-canvas");
const output = document.querySelector("#output");
const lines = [];
const decoders = new Map([[1, new TextDecoder()], [2, new TextDecoder()]]);
const result = (globalThis.velvetWebTest = { lines, done: false, exit: null, error: null, canvas });

// Each `act` of a test waits here for the runner's answer.
const acts = new Map();
let nextAct = 0;
result.answered = ({ id, ok, value }) => {
  const { resolve, reject } = acts.get(id);
  acts.delete(id);
  if (ok) resolve(value);
  else reject(new Error(value));
};
const acted = (method, params) => new Promise((resolve, reject) => {
  acts.set(++nextAct, { resolve, reject });
  velvetAct(JSON.stringify({ id: nextAct, method, params: JSON.parse(params) }));
});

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

draw();
import("./velt_web.mjs").then(async ({ loadVelt, Deferred }) => {
  const gpuResponse = await fetch("./gpu.mjs");
  const gpuModule = gpuResponse.ok ? await import("./gpu.mjs") : null;
  let rt;
  const host = { canvas, Deferred, memory: () => rt.memory, starts: [], surface: () => 0 };
  const made = {};
  for (const name of ["typing", "platform", "input", "text", "kept", "files", "media", "mixer", "sound"]) {
    const { default: make } = await import(`./${name}.mjs`);
    await make.ready?.(host);
    made[`velvet:${name}`] = make(host);
  }
  const gpu = gpuModule === null ? null : gpuModule.gpuHost(await gpuModule.openDevice(), () => rt.memory, { copied: true, canvas });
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
