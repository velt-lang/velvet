// web: for the walks through the castle's page: what it and the program beside it say to each other (apps/castle-fall/src/begin.mjs), and a made-up program
// in place of that one. Both for `hand.open`, as they have to be there before the page is.
// And how a part of its picture looks.

/** `globalThis.castleSaid` is called with each step and answer of the program, if there is such a function, and `castleOrdered` with each order of the page. */
export const WATCH = `{ const Ordinary = MessageChannel; globalThis.MessageChannel = class extends Ordinary { constructor() {
  super();
  const { port1 } = this;
  port1.addEventListener("message", ({ data }) => { if (data && (data.threads !== undefined || data.taken !== undefined)) globalThis.castleSaid?.(data); });
  const post = port1.postMessage.bind(port1);
  port1.postMessage = (order, ...more) => { if (Array.isArray(order)) globalThis.castleOrdered?.(order); post(order, ...more); };
} }; }`;

/**
 * No worker starts. Where the program's would, `orders` has what each order is, `tell` says something in its place, and it says that it is there when
 * `begins`; `ends()` is a fault in it.
 */
export const madeUp = (begins = true) => `globalThis.orders = []; globalThis.Worker = class { constructor() { globalThis.ends = () => this.onerror({ message: "gone" }); } terminate() {}
  postMessage({ data }) { if (!data?.port) return; const { port } = data; port.onmessage = ({ data }) => orders.push(data[0]);
    globalThis.tell = (data) => port.postMessage({ moved: new Uint8Array(0), balls: [], ms: 1, rest: 0, awake: 0, ...data });
    if (${begins}) port.postMessage({ threads: 1 }); } };`;

/** For `tab.evaluate`: a part of the picture, as shares of it, in 64 squares: how bright they are. */
export const squaresOf = ([x, y, w, h]) => `(() => { const c = document.querySelector("#app");
  const [w, h] = [Math.floor(c.width * ${w}), Math.floor(c.height * ${h})];
  const { data } = c.getContext("2d").getImageData(c.width * ${x}, c.height * ${y}, w, h);
  const all = new Array(64).fill(0);
  for (let i = 0; i < w * h; i++) all[Math.floor((i % w) * 8 / w) + 8 * Math.floor(Math.floor(i / w) * 8 / h)] += (data[i * 4] + data[i * 4 + 1] + data[i * 4 + 2]) * 64 / (w * h);
  return all; })()`;

/** How far apart two of these are where they differ most. */
export const far = (a, b) => Math.max(...a.map((n, i) => Math.abs(n - b[i])));
