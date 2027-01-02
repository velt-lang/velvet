// castle-light: the page's side of the castle that falls by itself: castle-fall in a worker, whose files lie in the folder `fall` beside the page's.

export default function real(host) {
  let [worker, ms, rest, threads] = [null, 0, 0, 1];
  const steps = [];
  let now = { moved: new Uint8Array(0), balls: [], awake: 0, at: 0 };
  return {
    real_start() {
      worker = new Worker(`${host.home}fall/worker.mjs`, { type: "module" });
      worker.onmessage = ({ data }) => {
        if (data.threads) threads = data.threads;
        else steps.push({ ...data, at: performance.now() });
      };
      worker.onerror = (e) => console.error(`castle-light: the worker: ${e.message}`);
    },
    real_order: (...order) => worker.postMessage(order),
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
    real_balls: () => now.balls.length / 3,
    real_ball: (i, n) => now.balls[i * 3 + n],
    real_threads: () => threads,
    real_ms: () => ms,
    real_rest: () => rest,
    real_awake: () => now.awake,
    real_at: () => now.at,
  };
}
