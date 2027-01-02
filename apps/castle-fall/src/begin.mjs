// castle-fall: starts the program that lies beside it, from the page (apps/castle/src/web/real.mjs): it takes workers of its own (velt_threads.mjs), and
// `port` is the way between the two (fall.mjs). On a page without the two headers that shared memory needs the same program runs on one thread.

import { runVelt } from "./velt_threads.mjs";

/** So many take part in a step at most (lib.velt of velvet/3d/physics), and the program keeps one more that never does. A core is left for the page. */
const [PARTS, KEPT] = [4, 1];

/** Ends with the program. */
export default (port) => runVelt(fetch(new URL("program.wasm", import.meta.url)), {
  workers: Math.max(Math.min(navigator.hardwareConcurrency - 1, PARTS), 1) + KEPT,
  host: new URL("host.mjs", import.meta.url),
  data: { port },
  transfer: [port],
});
