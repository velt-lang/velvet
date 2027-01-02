// castle: real.mjs starts the stones' program: the page hears what that says, and is told once where there is none or none any more.
//   node --test apps/castle/tests/start.test.mjs

import assert from "node:assert/strict";
import { it } from "node:test";
import { start } from "../src/web/real.mjs";

/** A promise, and what ends it. */
const later = () => {
  let [done, fail] = [];
  const promise = new Promise((...both) => ([done, fail] = both));
  return { promise, done, fail };
};

/** The page, with a deadline that comes when `late` is called, and a first file and a program that do what the test says. */
function page() {
  const [file, program, started, failed, heard] = Array.from({ length: 5 }, later);
  const all = { file, program, started, failed, heard, why: [], starts: 0, waits: true };
  const timer = {};
  all.order = start(() => file.promise, (data) => heard.done(data), (why) => void (all.why.push(why), failed.done()), {
    after: (f) => ((all.late = () => all.waits && f()), timer),
    stop: (which) => void (all.waits &&= which !== timer),
  });
  all.comes = () => file.done({ default: (port) => {
    all.starts += 1;
    all.port = port;
    started.done();
    return program.promise;
  } });
  return all;
}
/** What was asked for before has been done: no timer, only its turn. */
const turn = () => new Promise((done) => setImmediate(done));

it("what is ordered before the program is there waits for it, and it is heard", async () => {
  const all = page();
  all.order([1, 2, 3]);
  all.comes();
  await all.started.promise;
  const got = later();
  all.port.onmessage = ({ data }) => got.done(data);
  assert.deepEqual(await got.promise, [1, 2, 3]);
  all.port.postMessage({ threads: 3 });
  assert.deepEqual(await all.heard.promise, { threads: 3 });
  assert.equal(all.waits, false, "the deadline is over with its first word");
  all.program.done(0);
  await all.failed.promise;
  assert.deepEqual(all.why, ["it ended, with 0"]);
});

it("a program that throws is told, and so is a file that doesn't come", async () => {
  for (const what of ["program", "file"]) {
    const all = page();
    if (what === "program") all.comes();
    all[what].fail(new Error("no memory"));
    await all.failed.promise;
    all.late();
    assert.deepEqual(all.why, ["no memory"]);
  }
});

it("one that says nothing is told once, whatever it does later", async () => {
  const all = page();
  all.comes();
  await all.started.promise;
  all.late();
  all.program.done(0);
  await turn();
  assert.deepEqual(all.why, ["it says nothing"]);
});

it("a file that comes after the deadline starts nothing", async () => {
  const all = page();
  all.late();
  assert.deepEqual(all.why, ["it says nothing"]);
  all.comes();
  await turn();
  assert.deepEqual([all.starts, all.why], [0, ["it says nothing"]]);
});
