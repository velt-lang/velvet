// castle-fall: the entry of the worker: starts the program that lies beside it, which takes workers of its own (velt_threads.mjs), and hands on what the page
// and the program say to each other. On a page without the two headers that shared memory needs the same program runs in one.

import { runVelt } from "./velt_threads.mjs";

/** So many take part in a step at most (lib.velt of velvet/3d/physics), and the program keeps one more that never does. A core is left for the page. */
const [PARTS, KEPT] = [4, 1];

const { port1, port2 } = new MessageChannel();
self.onmessage = ({ data }) => port1.postMessage(data);
port1.onmessage = ({ data }) => self.postMessage(data, data.moved ? [data.moved.buffer] : []);
await runVelt(fetch(new URL("program.wasm", import.meta.url)), {
  workers: Math.max(Math.min(navigator.hardwareConcurrency - 1, PARTS), 1) + KEPT,
  host: new URL("host.mjs", import.meta.url),
  data: { port: port2 },
  transfer: [port2],
});
