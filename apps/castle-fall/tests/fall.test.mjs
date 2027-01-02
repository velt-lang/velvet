// castle-fall: fall.mjs, the way between the page and the program: each wait ends by what it waits for, and a step says which orders it knows of.
//   node --test apps/castle-fall/tests/fall.test.mjs

import assert from "node:assert/strict";
import { afterEach, it } from "node:test";
import fall from "../src/fall.mjs";

/** All messages and timers that are on their way have come. */
const quiet = () => new Promise((done) => setTimeout(done, 20));
const ended = (promise) => Promise.race([promise, quiet().then(() => "waits")]);
const channels = [];
const Ordinary = globalThis.MessageChannel;
globalThis.MessageChannel = class extends Ordinary { constructor() { super(); channels.push(this); } };
afterEach(() => channels.splice(0).forEach(({ port1 }) => port1.close()));

function made() {
  const port = { said: [], postMessage: (data) => void port.said.push(data) };
  return { port, program: fall({ port }), order: (...data) => port.onmessage({ data }) };
}

it("a short wait ends by itself, a long one by its timer, and one for an order only by that", async () => {
  const { program, order } = made();
  assert.equal(await ended(program.fall_order(1)), 0);
  assert.equal(await ended(program.fall_order(8)), 0);
  const last = program.fall_order(-1);
  assert.equal(await ended(last), "waits");
  order(1, 5, 6, 7, 0, 1);
  assert.equal(await last, 1);
  assert.equal(program.fall_number(2), 7);
});

for (const ms of [1, 8]) {
  it(`what is left of a wait of ${ms} ms that an order ended doesn't end the next one`, async () => {
    const { program, order } = made();
    const short = program.fall_order(ms);
    order(2);
    assert.equal(await short, 2);
    assert.equal(await ended(program.fall_order(-1)), "waits");
  });
}

it("a picture ends a wait whose timer is late, but not one that has long to go, nor one for an order", { timeout: 5000 }, async (t) => {
  // (A clock of its own, and timers that never come.)
  let clock = 1000;
  t.mock.method(performance, "now", () => clock);
  t.mock.method(globalThis, "setTimeout", () => 0);
  const { program, order } = made();
  /** Whether it has ended, once all that is on its way without a timer is there. */
  const over = async (wait) => {
    let is = false;
    wait.then(() => (is = true));
    await new Promise((done) => setImmediate(done));
    return is;
  };
  const wait = program.fall_order(20);
  clock = 1015.9;
  order(0);
  assert.equal(await over(wait), false, "it has over 4 ms to go");
  clock = 1016;
  order(0);
  assert.equal(await over(wait), true);
  assert.equal(await wait, 0);
  const last = program.fall_order(-1);
  clock = 9000;
  order(0);
  assert.equal(await over(last), false, "an order is waited for");
  order(3, 5);
  assert.equal(await last, 3);
});

it("a step says how many balls and new castles were ordered before it, and no other order counts", async () => {
  const { port, program, order } = made();
  for (const what of [[1, 0, 0, 0, 0, 1], [3, 5], [2], [4, 1], [1, 0, 0, 0, 0, 1]]) order(...what);
  const taken = [];
  for (let n = 0; n < 5; n++) {
    await program.fall_order(-1);
    program.fall_ball(1, 2, 3, n);
    program.fall_done(new Uint8Array(64), 1, 0, 0, 1, 0);
    taken.push(port.said.at(-1).taken);
  }
  assert.deepEqual(taken, [1, 1, 2, 2, 3]);
  assert.equal(port.said.at(-1).moved.length, 32);
  assert.deepEqual(port.said.at(-1).balls, [1, 2, 3, 4]);
});
