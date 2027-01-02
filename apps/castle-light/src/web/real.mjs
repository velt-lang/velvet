// castle-light: the page's side of the castle that falls by itself: castle-fall in a worker, whose files lie in the folder `fall` beside the page's.

export default function real(host) {
  let [worker, ms] = [null, 0];
  const steps = [];
  let now = { moved: [], balls: [], awake: 0, at: 0 };
  return {
    real_start() {
      worker = new Worker(`${host.home}fall/worker.mjs`, { type: "module" });
      worker.onmessage = ({ data }) => void steps.push({ ...data, at: performance.now() });
      worker.onerror = (e) => console.error(`castle-light: the worker: ${e.message}`);
    },
    real_order: (...order) => worker.postMessage(order),
    real_take() {
      if (steps.length === 0) return 0;
      now = steps.shift();
      if (now.again) return 2;
      ms = now.ms;
      return 1;
    },
    real_count: () => now.moved.length / 8,
    real_stone: (i, n) => now.moved[i * 8 + n],
    real_balls: () => now.balls.length / 3,
    real_ball: (i, n) => now.balls[i * 3 + n],
    real_ms: () => ms,
    real_awake: () => now.awake,
    real_at: () => now.at,
  };
}
