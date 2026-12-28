// web: the liquid's page: asks for the card, then runs the program on its canvas. `?grains=8000`: so many, whatever the machine
// holds; `&thread`: worked out by the processor;
// `&hue=1`; `&copied`: gpu.mjs, for a browser without a window.
import { loadVelt } from "./velt_web.mjs";
import { gpuHost, openDevice } from "./gpu.mjs";

const canvas = document.querySelector("canvas");
const line = document.querySelector("small");
const how = new URLSearchParams(location.search);
const seen = (globalThis.velvet = { pictures: 0, figures: null, rate: 0, since: performance.now(), ended: null });

/** What fingers and the mouse do, kept until the program asks. */
function listen() {
  let all = [];
  const say = (what) => (e) => all.push(`${what} ${e.pointerId} ${e.offsetX} ${e.offsetY}`);
  canvas.addEventListener("pointerdown", (e) => {
    if (e.button !== 0) return;
    canvas.setPointerCapture(e.pointerId);
    say("down")(e);
  });
  // (Only those that are down: nobody asks for the others.)
  canvas.addEventListener("pointermove", (e) => e.buttons & 1 && say("move")(e));
  canvas.addEventListener("pointerup", say("up"));
  canvas.addEventListener("pointercancel", say("up"));
  canvas.addEventListener("contextmenu", (e) => e.preventDefault());
  return () => {
    const said = all.join("\n");
    all = [];
    return said;
  };
}

let hue = Number(how.get("hue") ?? 0) % 3 || 0;
for (const input of document.querySelectorAll("input")) {
  input.checked = Number(input.value) === hue;
  input.addEventListener("change", () => (hue = Number(input.value)));
}

async function run() {
  const [device, code] = await Promise.all([openDevice(), fetch("./liquid.wasm").then((r) => r.arrayBuffer())]);
  let rt = null;
  const gpu = gpuHost(device, () => rt.memory, { copied: how.has("copied") });
  const handle = gpu.shows(canvas);
  const page = {
    canvas: () => handle,
    width: () => canvas.clientWidth,
    height: () => canvas.clientHeight,
    density: () => Math.min(devicePixelRatio, 3),
    touched: listen(),
    hue: () => hue,
    thread: () => (how.has("thread") ? 1 : 0),
    asked: () => Number(how.get("grains") ?? 0) || 0,
    told(grains, step, draw, scale) {
      const now = performance.now();
      seen.rate = Math.round((60 * 1000) / (now - seen.since));
      seen.since = now;
      seen.figures = { grains, step, draw, scale };
      line.textContent = `${grains.toLocaleString("en")} grains ` + (how.has("thread") ? `· step ${step.toFixed(1)} ms · drawing ${draw.toFixed(1)} ms` : `on the graphics card · ${seen.rate} pictures a second`);
    },
    async frame() {
      await gpu.painted;
      const ms = await new Promise(requestAnimationFrame);
      seen.pictures += 1;
      return ms / 1000;
    },
  };
  rt = await loadVelt(code, { imports: { "velvet:gpu": gpu.imports, "velvet:page": page } });
  Object.assign(seen, { gpu, card: device.velvetName });
  rt.enter(() => rt.exports.velt_start());
  seen.ended = await rt.done;
}

run().catch((e) => {
  seen.failed = `${e.stack ?? e}`;
  console.error(seen.failed);
  document.body.append(Object.assign(document.createElement("p"), { textContent: e.message }));
  canvas.remove();
});
