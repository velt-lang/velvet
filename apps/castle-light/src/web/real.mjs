// castle-light: the page's side of the castle that falls by itself: castle-fall in a worker, whose files lie in the folder `fall` beside the page's.

export default function real(host) {
  let [worker, ms, rest, threads, sent] = [null, 0, 0, 0, 0];
  const steps = [];
  let now = { moved: new Uint8Array(0), balls: [], awake: 0, at: 0, taken: 0 };
  /** The orders that are answered (fall.mjs). */
  const [BALL, AGAIN, LOOKS] = [1, 2, 4];
  // (A step says only what it moved, so none may be left out: where nobody looks none is done.)
  const looks = () => worker.postMessage([LOOKS, document.hidden ? 1 : 0]);
  return {
    real_start() {
      worker = new Worker(`${host.home}fall/worker.mjs`, { type: "module" });
      worker.onmessage = ({ data }) => {
        if (data.threads) threads = data.threads;
        else steps.push({ ...data, at: performance.now() });
      };
      worker.onerror = (e) => {
        console.error(`castle-light: the worker: ${e.message}`);
        // (It never began: the page goes on as the one whose stones go by a formula.)
        if (threads === 0) {
          location.hash = "#laid";
          location.reload();
        }
      };
      document.addEventListener("visibilitychange", looks);
      if (document.hidden) looks();
    },
    real_order(...order) {
      if (order[0] === BALL || order[0] === AGAIN) sent += 1;
      worker.postMessage(order);
    },
    real_waits: () => (now.taken < sent || steps.length > 0 ? 1 : 0),
    real_take() {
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
