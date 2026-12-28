// web: the browser runner before GPU support: draws a known canvas picture and collects input.

const canvas = document.querySelector("#velvet-canvas");
const context = canvas.getContext("2d", { alpha: false });
const events = [];
const state = (globalThis.velvetWebRunner = {
  ready: false,
  frames: 0,
  events,
  canvas,
});

function size() {
  const scale = globalThis.devicePixelRatio || 1;
  const width = Math.max(Math.round(canvas.clientWidth * scale), 1);
  const height = Math.max(Math.round(canvas.clientHeight * scale), 1);
  if (canvas.width !== width || canvas.height !== height) {
    canvas.width = width;
    canvas.height = height;
  }
  context.setTransform(scale, 0, 0, scale, 0, 0);
  return [canvas.clientWidth, canvas.clientHeight];
}

function draw() {
  const [width, height] = size();
  context.fillStyle = "#f4f2ee";
  context.fillRect(0, 0, width, height);
  const box = Math.min(width, height) * 0.25;
  context.fillStyle = "#3b62e0";
  context.fillRect(width / 2 - box, height / 2 - box / 2, box * 2, box);
  state.frames += 1;
  state.ready = true;
  document.body.dataset.ready = "true";
  document.body.dataset.frames = String(state.frames);
}

function event(type, detail) {
  events.push({ type, ...detail });
  document.body.dataset.events = String(events.length);
}

canvas.addEventListener("pointerdown", (e) => event("pointerdown", { x: e.offsetX, y: e.offsetY }));
canvas.addEventListener("pointerup", (e) => event("pointerup", { x: e.offsetX, y: e.offsetY }));
canvas.addEventListener("pointermove", (e) => event("pointermove", { x: e.offsetX, y: e.offsetY }));
canvas.addEventListener("keydown", (e) => event("keydown", { key: e.code }));
canvas.addEventListener("keyup", (e) => event("keyup", { key: e.code }));
globalThis.addEventListener("resize", draw);
draw();
