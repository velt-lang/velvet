// web: the page: asks for the card, then runs the program on its canvas. `?box` and the like choose the program; `&copied`: gpu.mjs.
import { loadVelt } from "./velt_web.mjs";
import { gpuHost, lending, openDevice } from "./gpu.mjs";
import { textHost } from "./text.mjs";

const began = performance.now();
const canvas = document.querySelector("canvas");
const told = (globalThis.velvet = { pictures: 0, ended: null, times: {} });

async function run() {
  const [program = "box", ...how] = location.search.slice(1).split("&");
  const [device, code] = await Promise.all([openDevice(), fetch(`./${program}.wasm`).then((r) => r.arrayBuffer())]);
  told.times.loaded = performance.now() - began;
  let rt = null;
  const memory = () => rt.memory;
  const gpu = gpuHost(device, memory, { copied: how.includes("copied") });
  const text = textHost(lending(memory), memory);
  const handle = gpu.shows(canvas);
  const page = {
    canvas: () => handle,
    width: () => canvas.clientWidth,
    height: () => canvas.clientHeight,
    density: () => devicePixelRatio,
    frame: () => new Promise((go) => requestAnimationFrame((ms) => {
      told.pictures += 1;
      go(ms / 1000);
    })),
  };
  rt = await loadVelt(code, { imports: { "velvet:gpu": gpu.imports, "velvet:text": text.imports, "velvet:page": page } });
  Object.assign(told, { gpu, text, memory });
  told.times.compiled = performance.now() - began;
  rt.enter(() => rt.exports.velt_start());
  told.times.started = performance.now() - began;
  told.ended = await rt.done;
}

run().catch((e) => {
  told.failed = `${e.stack ?? e}`;
  console.error(told.failed);
  document.body.append(Object.assign(document.createElement("p"), { textContent: e.message }));
  canvas.remove();
});
