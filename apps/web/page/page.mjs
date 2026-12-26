// web: the page: asks for the card, then runs the program on its canvas. `?app`, `?plain`, `?cube` or `?box` is the program;
// `&copied`: gpu.mjs; `&quiet`: without the line of figures at the bottom.
import { loadVelt } from "./velt_web.mjs";
import { gpuHost, lending, openDevice } from "./gpu.mjs";
import { textHost } from "./text.mjs";

const canvas = document.querySelector("canvas");
const told = (globalThis.velvet = { pictures: 0, drawn: 0, longest: 0, sum: 0, ended: null, times: {} });
const since = () => performance.now();

/** Our numbers for keys (velvet-platform's `Key`) by the browser's names. */
const KEYS = { Space: 32, Quote: 39, Comma: 44, Minus: 45, Period: 46, Slash: 47, Semicolon: 59, Equal: 61, BracketLeft: 91,
  Backslash: 92, BracketRight: 93, Backquote: 96, Escape: 256, Enter: 257, NumpadEnter: 257, Tab: 258, Backspace: 259, Insert: 260,
  Delete: 261, ArrowRight: 262, ArrowLeft: 263, ArrowDown: 264, ArrowUp: 265, PageUp: 266, PageDown: 267, Home: 268, End: 269 };
const keyOf = (code) => KEYS[code] ?? (/^Key[A-Z]$/.test(code) ? code.charCodeAt(3) : /^Digit\d$/.test(code) ? code.charCodeAt(5)
  : /^F\d+$/.test(code) ? 289 + Number(code.slice(1)) : -1);
const modsOf = (e) => (e.shiftKey ? 1 : 0) | (e.ctrlKey ? 2 : 0) | (e.altKey ? 4 : 0) | (e.metaKey ? 8 : 0);

/** Keeps what the user does on the canvas until the program asks. */
function listen() {
  let all = [];
  const say = (kind, ...numbers) => all.push(kind + numbers.join(" "));
  const on = (name, fn, target = canvas) => target.addEventListener(name, fn, { passive: false });
  const finger = (phase) => (e) => {
    if (e.pointerType === "mouse") return false;
    say("f", e.pointerId % 1000, phase, e.offsetX, e.offsetY);
    return true;
  };
  on("pointermove", (e) => {
    if (finger(1)(e)) return;
    for (const p of e.getCoalescedEvents?.() ?? [e]) say("m", p.offsetX, p.offsetY, modsOf(e));
  });
  on("pointerdown", (e) => {
    canvas.focus();
    canvas.setPointerCapture(e.pointerId);
    if (finger(0)(e)) return;
    say("m", e.offsetX, e.offsetY, modsOf(e));
    say("b", e.offsetX, e.offsetY, modsOf(e), 1, [0, 2, 1][e.button] ?? 0);
  });
  on("pointerup", (e) => finger(2)(e) || say("b", e.offsetX, e.offsetY, modsOf(e), 0, [0, 2, 1][e.button] ?? 0));
  on("pointercancel", finger(3));
  on("pointerleave", (e) => e.pointerType === "mouse" && say("l"));
  on("contextmenu", (e) => e.preventDefault());
  on("wheel", (e) => {
    e.preventDefault();
    const unit = e.deltaMode === 1 ? 20 : e.deltaMode === 2 ? canvas.clientHeight : 1;
    say("w", e.offsetX, e.offsetY, -e.deltaX * unit, -e.deltaY * unit, 1, modsOf(e));
  });
  on("keydown", (e) => {
    const key = keyOf(e.code);
    if (key >= 290) return;
    e.preventDefault();
    say("k", key, modsOf(e), 1, e.repeat ? 1 : 0);
    if ([...e.key].length === 1 && !e.ctrlKey && !e.metaKey) all.push("t" + e.key);
  });
  on("keyup", (e) => say("k", keyOf(e.code), modsOf(e), 0, 0));
  on("focus", () => say("a", 1));
  on("blur", () => say("a", 0));
  return () => {
    const said = all.join("\n");
    all = [];
    return said;
  };
}

async function run() {
  const [program = "app", ...how] = location.search.slice(1).split("&").filter((p) => p !== "");
  const [device, code] = await Promise.all([openDevice(), fetch(`./${program}.wasm`).then((r) => r.arrayBuffer())]);
  told.times.loaded = since();
  told.card = device.velvetName;
  let rt = null;
  const memory = () => rt.memory;
  const gpu = gpuHost(device, memory, { copied: how.includes("copied") });
  const text = textHost(lending(memory), memory);
  const [handle, events] = [gpu.shows(canvas), listen()];
  const page = {
    canvas: () => handle,
    width: () => canvas.clientWidth,
    height: () => canvas.clientHeight,
    density: () => devicePixelRatio,
    // (For grow.velt.)
    things: () => gpu.things,
    memory: () => memory().buffer.byteLength,
    events,
    cursor: (name) => void (canvas.style.cursor = name),
    drawn(ms) {
      told.times.first ??= since();
      told.drawn += 1;
      // (The first by itself: it makes what the others use.)
      if (told.drawn === 1) return void (told.firstTook = ms);
      told.sum += ms;
      told.longest = Math.max(told.longest, ms);
    },
    async frame() {
      await gpu.painted;
      const ms = await new Promise(requestAnimationFrame);
      told.pictures += 1;
      return ms / 1000;
    },
  };
  rt = await loadVelt(code, { imports: { "velvet:gpu": gpu.imports, "velvet:text": text.imports, "velvet:page": page,
    "velvet:platform": { missing: (name) => { throw new Error(`velvet:platform: ${name}: not in a browser`); }, modifier: () => (/Mac|iPhone|iPad/.test(navigator.platform) ? 8 : 2) } } });
  Object.assign(told, { gpu, text, memory });
  told.times.compiled = since();
  if (!how.includes("quiet")) figures(code.byteLength);
  rt.enter(() => rt.exports.velt_start());
  told.times.started = since();
  told.ended = await rt.done;
}

/** What card and browser this is, and how long things took: one line at the bottom, anew each second. */
function figures(size) {
  const line = document.body.appendChild(document.createElement("div"));
  const others = document.body.appendChild(document.createElement("div"));
  for (const [name, what] of [["app", "Controls"], ["plain", "Core alone"], ["cube", "3D"], ["box", "Boxes"]]) {
    others.append(Object.assign(document.createElement("a"), { href: `?${name}`, textContent: what }), " ");
  }
  const browser = navigator.userAgentData?.brands?.at(-1);
  const name = browser ? `${browser.brand} ${browser.version}` : navigator.userAgent.split(" ").at(-1);
  setInterval(() => {
    const ms = (v) => `${v.toFixed(1)} ms`;
    line.textContent = `${told.card} · ${name} · module ${(size / 1e6).toFixed(2)} MB · first picture ${Math.round(told.times.first ?? 0)} ms after ` +
      `the page began (its first turn ${ms(told.times.started - told.times.compiled)}) · a picture ${ms(told.sum / Math.max(told.drawn - 1, 1))} (longest ${ms(told.longest)}) of processor, ${told.drawn} drawn · ` +
      `${(told.memory().buffer.byteLength / 1e6).toFixed(1)} MB · ${told.gpu.errors} errors`;
  }, 1000);
}

run().catch((e) => {
  told.failed = `${e.stack ?? e}`;
  console.error(told.failed);
  document.body.append(Object.assign(document.createElement("p"), { textContent: e.message }));
  canvas.remove();
});
