// castle-fall: what its program has of the worker that it runs in (worker.mjs): orders from the page, and the way back for where the stones are.

/** Numbers of a stone: which it is, its place and its turn. */
const ROW = 8;

export default function fall(host) {
  const { port } = host;
  const orders = [];
  let [numbers, wake] = [[], null];
  let rows = new Float32Array(1024 * ROW);
  let [count, balls] = [0, []];
  port.onmessage = ({ data }) => {
    orders.push(data);
    wake?.();
  };
  const take = () => {
    const [what, ...given] = orders.shift();
    numbers = given;
    return what;
  };
  return {
    fall_order: (ms) => new Promise((done) => {
      if (orders.length > 0) return void done(take());
      let late = null;
      const over = () => {
        clearTimeout(late);
        wake = null;
        done(orders.length > 0 ? take() : 0);
      };
      wake = over;
      if (ms >= 0) late = setTimeout(over, ms);
    }),
    fall_number: (i) => numbers[i],
    fall_stone(...row) {
      if ((count + 1) * ROW > rows.length) {
        const more = new Float32Array(rows.length * 2);
        more.set(rows);
        rows = more;
      }
      rows.set(row, count * ROW);
      count += 1;
    },
    fall_ball: (x, y, z) => void balls.push(x, y, z),
    fall_done(ms, awake, again) {
      const moved = rows.slice(0, count * ROW);
      port.postMessage({ moved, balls, ms, awake, again }, [moved.buffer]);
      [count, balls] = [0, []];
    },
  };
}
