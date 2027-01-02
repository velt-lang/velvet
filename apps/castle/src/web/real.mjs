// castle: the page's side of the castle that falls by itself: castle-fall, whose files lie in the folder `fall` beside the page's.

const MISSING = "The stones of this castle fall in a second program, and that didn't start in this browser. Try a new version of it, or load the page again.";
const STOPPED = "The program that lets the stones fall has stopped because of a fault. Load the page again to build the castle anew.";

/** By then (ms) the program has said its first word, or it never will: it is a second's work on a slow machine, and its files may be long on their way. */
const LATE = 30000;

/**
 * Starts the program whose first file `load` gives (castle-fall's begin.mjs). `heard` gets what it says. `failed` is told once why there is none, or none
 * any more: a file didn't come, it didn't start, it ended, or it has said nothing for so long; then it isn't started later either. Gives the function that
 * sends it an order, which waits for it.
 */
export function start(load, heard, failed, { after = (f, ms) => setTimeout(f, ms), stop = (timer) => clearTimeout(timer) } = {}) {
  const { port1, port2 } = new MessageChannel();
  let over = false;
  const fails = (why) => {
    if (over) return;
    over = true;
    stop(timer);
    port1.close();
    failed(why);
  };
  const timer = after(() => fails("it says nothing"), LATE);
  port1.onmessage = ({ data }) => {
    stop(timer);
    heard(data);
  };
  const run = async () => {
    const { default: program } = await load();
    if (!over) fails(`it ended, with ${await program(port2)}`);
  };
  run().catch((error) => fails(error?.message ?? `${error}`));
  return (order) => port1.postMessage(order);
}

export default function real(host) {
  let [ms, rest, threads, sent, broken] = [0, 0, 0, 0, null];
  let post = null;
  const steps = [];
  let now = { moved: new Uint8Array(0), balls: [], awake: 0, at: 0, taken: 0 };
  /** The orders that are answered (fall.mjs). */
  const [BALL, AGAIN, LOOKS] = [1, 2, 4];
  /** Each picture, while something moves, is said as well: it wakes the program where its own timer is late. */
  const PICTURE = 0;
  // (A step says only what it moved, so none may be left out: where nobody looks none is done.)
  const looks = () => post([LOOKS, document.hidden ? 1 : 0]);
  return {
    real_start() {
      const heard = (data) => {
        if (data.threads) threads = data.threads;
        else {
          steps.push({ ...data, at: performance.now() });
          // TRIAL: castleTimes(): one row for each step: due, begun, done, sent, came here, given up so far, awake, then each helper's begin and end (0: none came).
          if (data.times.length > 0) (globalThis.castleTimes ??= []).push([...data.times.slice(0, 4), performance.now(), data.times[4], data.awake, ...data.times.slice(5)].map((ms) => Math.round(ms * 10) / 10));
        }
      };
      const failed = (why) => {
        console.error(`castle: the program of the stones: ${why}`);
        // (The next picture ends the page, which then says so: without that program no stone falls.)
        host.fault = () => (threads === 0 ? MISSING : STOPPED);
        broken = new Error(why);
      };
      post = start(() => import(`${host.home}fall/begin.mjs`), heard, failed);
      document.addEventListener("visibilitychange", looks);
      if (document.hidden) looks();
    },
    real_order(...order) {
      if (order[0] === BALL || order[0] === AGAIN) sent += 1;
      post(order);
    },
    real_waits: () => (broken !== null || now.taken < sent || steps.length > 0 ? 1 : 0),
    real_take() {
      if (broken !== null) throw broken;
      if (steps.length === 0) {
        post([PICTURE]);
        return 0;
      }
      now = steps.shift();
      if (now.again) return 2;
      [ms, rest] = [now.ms, now.rest];
      return 1;
    },
    real_rows(into) {
      into.set(now.moved);
      return now.moved.length / 32;
    },
    real_balls: () => now.balls.length / 4,
    real_ball: (i, n) => now.balls[i * 4 + n],
    real_threads: () => Math.max(threads, 1),
    real_ms: () => ms,
    real_rest: () => rest,
    real_awake: () => now.awake,
    real_at: () => now.at,
  };
}
