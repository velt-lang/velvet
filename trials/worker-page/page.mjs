// A page whose picture comes from a worker: whether it does, and how long a press takes. And the liquid's step on several cores.
import { start } from "./draw.mjs";

const webgl = new URLSearchParams(location.search).has("webgl");
const said = document.querySelector("#told");
const tell = (list, name, value, right) => {
  let at = [...list.children].find((e) => e.dataset.name === name);
  if (!at) {
    list.append(Object.assign(document.createElement("dt"), { textContent: name }), (at = document.createElement("dd")));
    at.dataset.name = name;
  }
  at.textContent = value;
  at.className = right === undefined ? "" : right ? "yes" : "no";
};
const middle = (all) => {
  if (all.length === 0) return "–";
  const s = all.toSorted((a, b) => a - b);
  return `${s[s.length >> 1].toFixed(1)}, at most ${s.at(-1).toFixed(1)} ms`;
};
const clock = () => performance.timeOrigin + performance.now();
const pause = (ms) => new Promise((done) => setTimeout(done, ms));

const canvas = document.querySelector("#worker");
const sizeOf = () => [Math.max(1, Math.round(canvas.clientWidth * devicePixelRatio)), Math.max(1, Math.round(canvas.clientHeight * devicePixelRatio))];
[canvas.width, canvas.height] = sizeOf();

tell(said, "Drawn from a worker", "waiting …");
tell(said, "By", webgl ? "WebGL" : "WebGPU");
tell(said, "crossOriginIsolated", crossOriginIsolated ? "yes" : "no", crossOriginIsolated);
tell(said, "Atomics.waitAsync", Atomics.waitAsync ? "yes" : "no", !!Atomics.waitAsync);
tell(said, "Cores", navigator.hardwareConcurrency ?? "not told");
tell(said, "Your presses", 0);

/** What the page sees of the canvas: the colour in its middle, or null where a browser doesn't let it look. */
const eye = document.createElement("canvas").getContext("2d", { willReadFrequently: true });
const sees = (of) => {
  try {
    eye.drawImage(of, of.width / 2, of.height / 2, 1, 1, 0, 0, 1, 1);
    const [red, , blue, solid] = eye.getImageData(0, 0, 1, 1).data;
    return solid === 0 ? null : red > blue ? 1 : 0;
  } catch {
    return null;
  }
};
/** Resolves with the ms until the page sees colour `wanted`; null: not within a second. */
const seen = (of, wanted, from) => new Promise((done) => {
  const look = () => {
    if (sees(of) === wanted) done(clock() - from);
    else if (clock() - from > 1000) done(null);
    else requestAnimationFrame(look);
  };
  requestAnimationFrame(look);
});

let worker;
let colour = 0;
const waiting = new Map();
let number = 0;
/** One change of colour in the worker: the ms until it heard, until its card had drawn, and until the page saw it. */
async function change(from) {
  const press = ++number;
  colour = 1 - colour;
  const sight = seen(canvas, colour, from);
  worker.postMessage({ press });
  const { heard, drawn } = await new Promise((done) => waiting.set(press, done));
  return { heard: heard - from, drawn: drawn - from, seen: await sight };
}

const mine = { heard: [], drawn: [], seen: [] };
const add = (to, one) => Object.entries(one).forEach(([k, v]) => v !== null && to[k].push(v));
canvas.addEventListener("pointerdown", async (e) => {
  e.preventDefault();
  if (!ready) return;
  const one = await change(performance.timeOrigin + e.timeStamp);
  add(mine, one);
  tell(said, "Your presses", mine.heard.length);
  tell(said, "… heard by the worker after", middle(mine.heard));
  tell(said, "… drawn by the card after", middle(mine.drawn));
  tell(said, "… seen by the page after", middle(mine.seen));
});

/** The same on the page itself, to compare. */
async function onPage() {
  const other = Object.assign(document.createElement("canvas"), { width: 200, height: 200 });
  const board = await start(other, webgl);
  const all = { drawn: [], seen: [] };
  let on = 0;
  for (let i = 0; i < 40; i++) {
    await pause(40 + Math.random() * 20);
    const from = clock();
    on = 1 - on;
    const sight = seen(other, on, from);
    await board.turn();
    add(all, { drawn: clock() - from, seen: await sight });
  }
  return all;
}

let ready = false;
try {
  worker = new Worker(new URL("./worker.mjs", import.meta.url), { type: "module" });
  const began = clock();
  await new Promise((done, failed) => {
    worker.onerror = (e) => failed(new Error(e.message || "the worker didn't start"));
    worker.onmessage = ({ data }) => (data.error ? failed(new Error(data.error)) : done());
    const away = canvas.transferControlToOffscreen();
    worker.postMessage({ canvas: away, webgl }, [away]);
    setTimeout(() => failed(new Error("no answer in 20 s")), 20000);
  });
  tell(said, "First picture from the worker after", `${(clock() - began).toFixed(0)} ms`);
  worker.onmessage = ({ data }) => {
    if (data.error) return tell(said, "Drawn from a worker", `no: ${data.error}`, false);
    waiting.get(data.press)?.(data);
    waiting.delete(data.press);
  };
  let last = "";
  new ResizeObserver(() => {
    const size = sizeOf();
    if (`${size}` !== last) worker.postMessage({ size });
    last = `${size}`;
  }).observe(canvas);
  ready = true;
  const all = { heard: [], drawn: [], seen: [] };
  for (let i = 0; i < 40; i++) {
    await pause(40 + Math.random() * 20);
    add(all, await change(clock()));
  }
  tell(said, "Drawn from a worker", all.seen.length > 0 ? "yes" : "the card says yes; look whether the box changes", all.seen.length > 0 ? true : undefined);
  tell(said, "40 by itself, worker: heard after", middle(all.heard));
  tell(said, "40 by itself, worker: drawn after", middle(all.drawn));
  tell(said, "40 by itself, worker: seen after", middle(all.seen));
  const page = await onPage();
  tell(said, "40 by itself, page: drawn after", middle(page.drawn));
  tell(said, "40 by itself, page: seen after", middle(page.seen));
} catch (error) {
  tell(said, "Drawn from a worker", `no: ${error.message}`, false);
}

const button = document.querySelector("#cores");
button.addEventListener("click", async () => {
  button.disabled = true;
  const list = document.querySelector("#liquid");
  const { runVelt } = await import("./velt_threads.mjs");
  for (const workers of [1, 2, 4]) {
    tell(list, `${workers} at work`, "…");
    let text = "";
    const decoder = new TextDecoder();
    try {
      const end = await runVelt(fetch("./liquid.wasm"), { workers, write: (_, bytes) => (text += decoder.decode(bytes.slice(), { stream: true })) });
      const [has, ...lines] = text.trim().split("\n");
      tell(list, `${workers} at work`, end === 0 ? `it had ${has}` : `ended with ${end}: ${text.slice(-80)}`, end === 0);
      for (const line of lines) {
        const [grains, ms, same] = line.split(";");
        tell(list, `${workers}: ${grains} grains`, `${ms}${same === "same" ? "" : `, ${same}`}`);
      }
    } catch (error) {
      tell(list, `${workers} at work`, `no: ${error.message}`, false);
    }
  }
  button.disabled = false;
});
