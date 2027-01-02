// castle-fall: what its program has of the worker that it runs in (worker.mjs): orders from the page, and the way back for where the stones are.

/** Bytes of a stone: which it is, its place and its turn. */
const ROW = 8 * 4;
/** The orders that are answered: each step and each new castle says how many of them there were before it. */
const [BALL, AGAIN] = [1, 2];
/** A browser's timer comes no sooner than this (ms) where one follows the other: a shorter wait is a turn of the worker's own, without one. */
const TIMER = 5;

export default function fall(host) {
  const { port } = host;
  const orders = [];
  let [numbers, wake, balls, taken] = [[], null, [], 0];
  const turns = new MessageChannel();
  const over = () => {
    const done = wake;
    wake = null;
    done?.(orders.length > 0 ? take() : 0);
  };
  // (Only for the wait that asked for it: an order may have ended that one, and the next lasts until there is another.)
  let turn = 0;
  turns.port1.onmessage = ({ data }) => void (data === turn && over());
  port.onmessage = ({ data }) => {
    orders.push(data);
    over();
  };
  const take = () => {
    const [what, ...given] = orders.shift();
    numbers = given;
    if (what === BALL || what === AGAIN) taken += 1;
    return what;
  };
  return {
    fall_begins: (threads) => port.postMessage({ threads }),
    fall_order: (ms) => new Promise((done) => {
      if (orders.length > 0) return void done(take());
      wake = done;
      turn += 1;
      if (ms < 0) return;
      if (ms < TIMER) return void turns.port2.postMessage(turn);
      setTimeout(() => wake === done && over(), ms - 1);
    }),
    fall_number: (i) => numbers[i],
    fall_ball: (...ball) => void balls.push(...ball),
    fall_done(rows, count, ms, rest, awake, again) {
      const moved = rows.slice(0, count * ROW);
      port.postMessage({ moved, balls, ms, rest, awake, again, taken }, [moved.buffer]);
      balls = [];
    },
  };
}
