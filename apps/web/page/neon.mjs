// web: the page of the city at night (apps/neon/src/web): asks for the card, runs the program on its canvas, and tells it what mouse,
// keys and fingers do. `?view=corner`: one still view; `&scale=1`: the city's size next to the page;
// `&images=half` or `full`: how large its painted images are; `&copied`: gpu.mjs.
import { loadVelt } from "./velt_web.mjs";
import { gpuHost, lending, openDevice } from "./gpu.mjs";
import { textHost } from "./text.mjs";

const canvas = document.querySelector("canvas");
const [bar, line, words, hint] = ["[role=progressbar]", "small", ".words", ".how"].map((q) => document.querySelector(q));
const how = new URLSearchParams(location.search);
const seen = (globalThis.velvet = { pictures: 0, drawn: 0, part: 0, times: {}, longest: 0, sum: 0, ended: null });

/** Velvet's numbers for the keys that the city knows (velvet-platform's `Key`). */
const KEYS = { ArrowRight: 262, ArrowLeft: 263, ArrowDown: 264, ArrowUp: 265, ShiftLeft: 340, ShiftRight: 344 };
const keyOf = (code) => KEYS[code] ?? (/^Key[A-Z]$/.test(code) ? code.charCodeAt(3) : -1);
/** So many points a finger goes for full speed, and so much a finger turns more than a mouse. */
const [REACH, TURN] = [56, 2.2];

/** Keeps what is done until the program asks. */
function listen() {
  let all = [];
  const fingers = new Map();
  const held = () => document.pointerLockElement === canvas;
  const key = (down) => (e) => {
    const k = keyOf(e.code);
    if (k < 0 || e.repeat || e.ctrlKey || e.metaKey || e.altKey) return;
    e.preventDefault();
    words.classList.add("walking");
    all.push(`key ${k} ${down}`);
  };
  addEventListener("keydown", key(1));
  addEventListener("keyup", key(0));
  addEventListener("blur", () => all.push("away 0"));
  document.addEventListener("pointerlockchange", () => {
    words.classList.toggle("walking", held());
    if (!held()) all.push("away 0");
  });
  canvas.addEventListener("pointerdown", (e) => {
    canvas.focus();
    if (e.pointerType === "mouse") {
      // (A browser may refuse, for a second after Escape for one: the next click asks again.)
      if (!held()) canvas.requestPointerLock()?.catch?.(() => {});
      return;
    }
    canvas.setPointerCapture(e.pointerId);
    words.classList.add("walking");
    const walks = e.clientX < innerWidth / 2 && ![...fingers.values()].some((f) => f.walks);
    fingers.set(e.pointerId, { walks, x: e.clientX, y: e.clientY });
  });
  canvas.addEventListener("pointermove", (e) => {
    if (e.pointerType === "mouse") {
      if (held()) all.push(`look ${e.movementX} ${e.movementY}`);
      return;
    }
    const f = fingers.get(e.pointerId);
    if (!f) return;
    const [dx, dy] = [e.clientX - f.x, e.clientY - f.y];
    if (f.walks) {
      const most = Math.max(Math.hypot(dx, dy), REACH);
      all.push(`stick ${dx / most} ${dy / most}`);
    } else {
      all.push(`look ${dx * TURN} ${dy * TURN}`);
      Object.assign(f, { x: e.clientX, y: e.clientY });
    }
  });
  const up = (e) => {
    if (fingers.get(e.pointerId)?.walks) all.push("stick 0 0");
    fingers.delete(e.pointerId);
  };
  canvas.addEventListener("pointerup", up);
  canvas.addEventListener("pointercancel", up);
  canvas.addEventListener("contextmenu", (e) => e.preventDefault());
  return () => {
    const said = all.join("\n");
    all = [];
    return said;
  };
}

const coarse = matchMedia("(pointer: coarse)").matches;
// (A tablet has less memory for them than a computer.)
const images = how.get("images") ?? (coarse ? "half" : "full");
if (coarse) hint.textContent = "Left thumb walks, right thumb looks around";

async function run() {
  const [device, code] = await Promise.all([openDevice(), fetch("./neon.wasm").then((r) => r.arrayBuffer())]);
  seen.times.loaded = performance.now();
  let rt = null;
  const memory = () => rt.memory;
  const gpu = gpuHost(device, memory, { copied: how.has("copied"), timed: true });
  const text = textHost(lending(memory), memory);
  const handle = gpu.shows(canvas);
  const page = {
    canvas: () => handle,
    width: () => canvas.clientWidth,
    height: () => canvas.clientHeight,
    density: () => Math.min(devicePixelRatio, 2),
    events: listen(),
    view: () => how.get("view") ?? "",
    scaled: () => Number(how.get("scale")) || 0,
    smaller: () => (images === "half" ? 1 : 0),
    took: () => gpu.timed.took,
    progress(part) {
      seen.part = part;
      bar.firstElementChild.style.transform = `scaleX(${part})`;
      bar.setAttribute("aria-valuenow", Math.round(part * 100));
    },
    drawn(ms, scale) {
      seen.drawn += 1;
      if (seen.drawn === 1) {
        [seen.times.first, seen.firstTook] = [performance.now(), ms];
        document.body.classList.add("up");
        return;
      }
      seen.sum += ms;
      [seen.longest, seen.scale] = [Math.max(seen.longest, ms), scale];
    },
    async frame() {
      await gpu.painted;
      const ms = await new Promise(requestAnimationFrame);
      seen.pictures += 1;
      return ms / 1000;
    },
  };
  const missing = (name) => { throw new Error(`velvet:platform: ${name}: not in a browser`); };
  rt = await loadVelt(code, { imports: { "velvet:gpu": gpu.imports, "velvet:text": text.imports, "velvet:page": page,
    "velvet:platform": { missing, modifier: () => 2 } } });
  Object.assign(seen, { gpu, memory, card: device.velvetName, size: code.byteLength });
  seen.times.compiled = performance.now();
  rt.enter(() => rt.exports.velt_start());
  let had = 0;
  setInterval(() => {
    if (seen.drawn < 2) return;
    const a = seen.drawn - had;
    had = seen.drawn;
    const mega = (bytes) => Math.round(bytes / 1e6);
    line.textContent = `${a} pictures a second at ${Math.round(seen.scale * 100)} % · card ${gpu.timed.took.toFixed(1)} ms, ${mega(gpu.held.textures)} MB of pictures and ${mega(gpu.held.buffers)} of numbers · here ${(seen.sum / (seen.drawn - 1)).toFixed(1)} ms, ${mega(memory().buffer.byteLength)} MB · first picture after ${(seen.times.first / 1000).toFixed(1)} s`;
  }, 1000);
  seen.ended = await rt.done;
}

run().catch((e) => {
  seen.failed = `${e.stack ?? e}`;
  console.error(seen.failed);
  document.body.append(Object.assign(document.createElement("p"), { textContent: e.message }));
});
