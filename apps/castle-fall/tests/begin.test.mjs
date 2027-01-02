// castle-fall: begin.mjs: the page hears what the program says, and is told once, and soon, where there is none or none any more.
//   node --test apps/castle-fall/tests/begin.test.mjs

import assert from "node:assert/strict";
import { it } from "node:test";
import begin from "../src/begin.mjs";

/** A program in place of the real one, and what the page is told of it. */
function made(run, late = 20) {
  const [said, why] = [[], []];
  let tell;
  const failed = new Promise((done) => (tell = done));
  const order = begin((data) => void said.push(data), (reason) => void (why.push(reason), tell()), { run, late });
  return { said, why, failed, order };
}
const soon = (ms = 60) => new Promise((done) => setTimeout(done, ms));

it("a program that throws, at once or later, is told once", async () => {
  for (const run of [() => { throw new Error("no memory"); }, async () => { await soon(5); throw new Error("no memory"); }]) {
    const { why, failed } = made(run);
    await failed;
    await soon();
    assert.deepEqual(why, ["no memory"]);
  }
});

it("one that says nothing is told after a while, and not where it has said something", async () => {
  // (It ends after that, which is no news.)
  const silent = made(() => soon(40));
  await silent.failed;
  await soon();
  assert.deepEqual(silent.why, ["it says nothing"]);
  let end;
  const slow = made((port) => { port.postMessage({ threads: 3 }); return new Promise((done) => (end = () => { port.close(); done(0); })); });
  await soon();
  assert.deepEqual([slow.said, slow.why], [[{ threads: 3 }], []]);
  end();
  await slow.failed;
  assert.deepEqual(slow.why, ["it ended, with 0"]);
});

it("what is ordered before the program is there waits for it", async () => {
  const got = [];
  const { order, failed } = made(async (port) => {
    await soon(5);
    port.onmessage = ({ data }) => void got.push(data);
    await soon(10);
    port.close();
  });
  order([1, 2, 3]);
  order([2]);
  await failed;
  assert.deepEqual(got, [[1, 2, 3], [2]]);
});
