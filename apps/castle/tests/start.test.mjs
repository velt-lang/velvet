// castle: real.mjs starts the stones' program: the page hears what that says, and is told once where there is none or none any more.
//   node --test apps/castle/tests/start.test.mjs

import assert from "node:assert/strict";
import { it } from "node:test";
import real, { start } from "../src/web/real.mjs";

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

it("the page says each picture once: when it has taken all steps there are", async () => {
  globalThis.document = { hidden: false, addEventListener() {} };
  const got = [];
  const [started, ordered, quits] = [later(), later(), later()];
  globalThis.stonesOfTheTest = (port) => {
    port.onmessage = ({ data }) => (got.push(data), data[0] === 3 && ordered.done());
    started.done(port);
    return quits.promise;
  };
  try {
    // (Its first file is this line: what the page puts behind its folder is a comment.)
    const page = real({ home: "data:text/javascript,export default (port) => globalThis.stonesOfTheTest(port);//" });
    page.real_start();
    const port = await started.promise;
    assert.equal(page.real_take(), 0);
    port.postMessage({ moved: new Uint8Array(0), balls: [], ms: 4, rest: 1, awake: 7, at: 1, taken: 0 });
    for (let i = 0; i < 1000 && page.real_waits() === 0; i++) await turn();
    assert.equal(page.real_take(), 1, "the step is there");
    assert.equal(page.real_awake(), 7);
    assert.equal(page.real_take(), 0, "and it was the only one");
    page.real_order(3, 5);
    await ordered.promise;
    assert.deepEqual(got, [[0], [0], [3, 5]]);
  } finally {
    quits.done(0);
    await turn();
    delete globalThis.stonesOfTheTest;
    delete globalThis.document;
  }
});
