// web: the smallest browser host: loads one Velt module and reports its output and end.

const canvas = document.querySelector("#velvet-canvas");
const context = canvas.getContext("2d", { alpha: false });
const output = document.querySelector("#output");
const lines = [];
const decoders = new Map([[1, new TextDecoder()], [2, new TextDecoder()]]);
const result = (globalThis.velvetWebTest = { lines, done: false, exit: null, error: null, canvas });

function say(text) {
  lines.push(text);
  output.textContent = lines.join("");
}

function draw() {
  canvas.width = Math.max(canvas.clientWidth, 8);
  canvas.height = Math.max(canvas.clientHeight, 8);
  context.fillStyle = "#f4f2ee";
  context.fillRect(0, 0, canvas.width, canvas.height);
}

draw();
import("./velt_web.mjs").then(async ({ loadVelt }) => {
  const gpuResponse = await fetch("./gpu.mjs");
  const gpuModule = gpuResponse.ok ? await import("./gpu.mjs") : null;
  let rt;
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
    imports: gpu === null ? {} : { "velvet:gpu": gpu.imports },
  });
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
