// castle: the page's side of the castle that falls by itself: castle-fall, whose files lie in the folder `fall` beside the page's.

const MISSING = "The stones of this castle fall in a second program, and that didn't start in this browser. Try a new version of it, or load the page again.";
const STOPPED = "The program that lets the stones fall has stopped because of a fault. Load the page again to build the castle anew.";

export default function real(host) {
  let [ms, rest, threads, sent, broken] = [0, 0, 0, 0, null];
  /** What is ordered before the program's first file is there. */
  const early = [];
  let post = (order) => void early.push(order);
  const steps = [];
  let now = { moved: new Uint8Array(0), balls: [], awake: 0, at: 0, taken: 0 };
  /** The orders that are answered (fall.mjs). */
  const [BALL, AGAIN, LOOKS] = [1, 2, 4];
  // (A step says only what it moved, so none may be left out: where nobody looks none is done.)
  const looks = () => post([LOOKS, document.hidden ? 1 : 0]);
  return {
    real_start() {
      const heard = (data) => {
        if (data.threads) threads = data.threads;
        else steps.push({ ...data, at: performance.now() });
      };
      const failed = (why) => {
        console.error(`castle: the program of the stones: ${why}`);
        // (The next picture ends the page, which then says so: without that program no stone falls.)
        host.fault = () => (threads === 0 ? MISSING : STOPPED);
        broken = new Error(why);
      };
      import(`${host.home}fall/begin.mjs`).then(({ default: begin }) => {
        post = begin(heard, failed);
        for (const order of early.splice(0)) post(order);
      }).catch((error) => failed(error.message));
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
      if (steps.length === 0) return 0;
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
