// castle-fall: starts the program that lies beside it, from the page: it takes workers of its own (velt_threads.mjs), and a port is the way between the two
// (fall.mjs). On a page without the two headers that shared memory needs the same program runs on one thread.

/** So many take part in a step at most (lib.velt of velvet/3d/physics), and the program keeps one more that never does. A core is left for the page. */
const [PARTS, KEPT] = [4, 1];
/** By then (ms) the program has said its first word, or it never will: it is a second's work on a slow machine, and the files may be long on their way. */
const LATE = 30000;

async function program(port) {
  const { runVelt } = await import("./velt_threads.mjs");
  return runVelt(fetch(new URL("program.wasm", import.meta.url)), {
    workers: Math.max(Math.min(navigator.hardwareConcurrency - 1, PARTS), 1) + KEPT,
    host: new URL("host.mjs", import.meta.url),
    data: { port },
    transfer: [port],
  });
}

/**
 * `heard` gets what the program says. `failed` is told once why there is no program, or none any more: it didn't start, ended, or has said nothing for so
 * long. Gives the function that sends it an order.
 */
export default function begin(heard, failed, { run = program, late = LATE } = {}) {
  const { port1, port2 } = new MessageChannel();
  let timer = null;
  const fails = (why) => {
    clearTimeout(timer);
    port1.close();
    const tell = failed;
    failed = () => {};
    tell(why);
  };
  timer = setTimeout(() => fails("it says nothing"), late);
  port1.onmessage = ({ data }) => {
    clearTimeout(timer);
    heard(data);
  };
  // (Also what goes wrong before there is a promise of it.)
  (async () => await run(port2))().then((code) => fails(`it ended, with ${code}`), (error) => fails(error?.message ?? `${error}`));
  return (order) => port1.postMessage(order);
}
