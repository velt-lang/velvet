// common: the apps' server functions behind Velt's own web server (../server/listen.velt), asked by hand, as anybody on the network can: node --test.
// usage: node --test listen.test.mjs, with $LISTEN the server's program.

import assert from "node:assert/strict";
import { spawn } from "node:child_process";
import { connect } from "node:net";
import { createInterface } from "node:readline";
import { after, test } from "node:test";

const server = spawn(process.env.LISTEN, [], { stdio: ["ignore", "pipe", "inherit"] });
after(() => server.kill());
/** So long a test waits for something that should come at once. */
const PATIENCE = 10000;
const port = await new Promise((done, failed) => {
  createInterface({ input: server.stdout }).once("line", done);
  server.once("exit", () => failed(new Error("the server ended before it said its port")));
  server.once("error", failed);
  setTimeout(() => failed(new Error("the server didn't say its port")), PATIENCE).unref();
}).catch((e) => {
  server.kill();
  throw e;
});
const at = `http://127.0.0.1:${port}`;

/** A call as a program of the app sends it; `more` is set, or with null taken away. */
async function call(name, body = "{}", more = {}) {
  const headers = { "content-type": "application/json", "x-velvet-rpc": "", ...more };
  for (const [key, value] of Object.entries(headers)) if (value === null) delete headers[key];
  const answer = await fetch(`${at}/rpc/${name}`, { method: "POST", headers, body, signal: AbortSignal.timeout(PATIENCE) });
  return { status: answer.status, text: await answer.text(), headers: answer.headers };
}
const forget = async () => assert.equal((await fetch(`${at}/forget`, { method: "POST" })).status, 204);
const books = async () => (await call("calls/books")).text;

test("a call is answered, signed as the app's and kept by nobody between", async () => {
  await forget();
  const { status, text, headers } = await call("calls/books");
  assert.deepEqual([status, text], [200, '{"v":["Kindred"]}']);
  assert.equal(headers.get("x-velvet-rpc"), "1");
  assert.equal(headers.get("cache-control"), "no-store");
});

test("a change says what is another now, and is there for the next call", async () => {
  await forget();
  assert.deepEqual(await call("calls/add", '{"v":{"title":"Emma"}}').then((a) => [a.status, a.text]), [200, '{"v":2,"k":["books"]}']);
  assert.equal(await books(), '{"v":["Kindred","Emma"]}');
  await forget();
  assert.equal(await books(), '{"v":["Kindred"]}');
});

test("an error meant for the caller arrives whole, and of one that wasn't nothing but a number", async () => {
  await forget();
  const taken = await call("calls/add", '{"v":{"title":"Kindred"}}');
  assert.equal(taken.status, 409);
  assert.deepEqual(JSON.parse(taken.text).e, { kind: "", says: "We have this one already.", code: "taken", issues: [] });
  const broken = await call("calls/broken");
  assert.equal(broken.status, 500);
  assert.match(JSON.parse(broken.text).e.says, /^Something went wrong here\. It is noted as \S+\.$/);
  assert.doesNotMatch(broken.text + [...broken.headers].join(), /database|10\.0\.0\.7/);
});

test("what was sent is of the type, or the function doesn't run", async () => {
  await forget();
  for (const body of ['{"v":{"title":7}}', '{"v":{"title":"Emma","owner":"me"}}', '{"v":{}}', "{}", "Emma", '{"v":{"title":"Emma"}']) {
    const { status, text } = await call("calls/add", body);
    assert.deepEqual([body, status, JSON.parse(text).e.kind], [body, 400, "input"]);
  }
  assert.equal((await call("calls/add", `{"v":{"title":"${"E".repeat(110 * 1024)}"}}`)).status, 413);
  assert.equal(await books(), '{"v":["Kindred"]}');
});

test("a stranger may not, and neither may another site's page or a form of one", async () => {
  await forget();
  assert.deepEqual(await call("calls/mine").then((a) => [a.status, JSON.parse(a.text).e.says]), [401, "Nobody is signed in."]);
  const add = '{"v":{"title":"Theirs"}}';
  assert.equal((await call("calls/add", add, { origin: "https://evil.example" })).status, 403);
  assert.equal((await call("calls/add", add, { origin: "http://apps.example.evil.example" })).status, 403);
  assert.equal((await call("calls/add", add, { "sec-fetch-site": "cross-site" })).status, 403);
  // (What a form of any page can send without asking: no header of ours, and a type that needs no leave.)
  assert.equal((await call("calls/add", add, { "x-velvet-rpc": null, "content-type": "text/plain" })).status, 403);
  assert.equal((await call("calls/add", add, { "content-type": "text/plain" })).status, 415);
  assert.equal(await books(), '{"v":["Kindred"]}');
});

test("what is no function of the app's isn't there, whatever is asked", async () => {
  assert.equal((await call("calls/none")).status, 404);
  assert.equal((await fetch(`${at}/rpc/calls/books`, { headers: { "x-velvet-rpc": "" } })).status, 404);
  assert.equal((await fetch(`${at}/elsewhere`)).status, 404);
});

test("many at once are each answered, and of two who add the same one does", async () => {
  await forget();
  const titles = Array.from({ length: 20 }, (_, i) => `Book ${i}`);
  const all = await Promise.all([...titles, ...titles].map((title) => call("calls/add", `{"v":{"title":"${title}"}}`)));
  // For each title one was first and the other was told so: never two of one and none of another.
  for (const [i, title] of titles.entries()) {
    assert.deepEqual([title, ...[all[i].status, all[i + 20].status].sort()], [title, 200, 409]);
  }
  assert.deepEqual(JSON.parse(await books()).v.sort(), ["Kindred", ...titles].sort());
});

/** The lines that a test has open, so that none is left when it ends, however it ends. */
const lines = new Set();

/**
 * A call over a socket of its own, whose body comes in two halves: the second when `go` says so, or never when that gives false, and the line is cut instead.
 * `half` is through once the head and the first half are out. The answer's status and text, or null for a line that was cut. A line that can't be made fails both.
 */
function slowly(name, body, go) {
  const line = connect(Number(port), "127.0.0.1");
  lines.add(line);
  const cut = Math.floor(body.length / 2);
  let heard = "";
  line.setEncoding("utf8").on("data", (piece) => (heard += piece));
  const broke = new Promise((_, failed) => line.once("error", failed));
  const half = Promise.race([broke, new Promise((out) => {
    line.once("connect", () => {
      const head = `POST /rpc/${name} HTTP/1.1\r\nhost: 127.0.0.1:${port}\r\ncontent-type: application/json\r\nx-velvet-rpc: \r\ncontent-length: ${Buffer.byteLength(body)}\r\nconnection: close\r\n\r\n`;
      line.write(head + body.slice(0, cut), out);
    });
  })]);
  const answer = Promise.race([broke, new Promise((done) => {
    line.once("close", () => {
      lines.delete(line);
      const [head, ...rest] = heard.split("\r\n\r\n");
      done(heard === "" ? null : { status: Number(head.split(" ")[1]), text: rest.join("\r\n\r\n") });
    });
  })]);
  half.then(go).then((rest) => (rest ? line.write(body.slice(cut)) : line.destroy()), () => line.destroy());
  return { half, answer };
}

/** `what`, or an error when it takes longer than a test waits. */
const within = (what, says) => Promise.race([what, new Promise((_, failed) => setTimeout(() => failed(new Error(says)), PATIENCE).unref())]);

test("forty whose bodies come slowly are each answered once, and nobody quick waits for them", async () => {
  await forget();
  let open = () => {};
  const gate = new Promise((done) => (open = () => done(true)));
  try {
    const slow = Array.from({ length: 40 }, (_, i) => slowly("calls/add", `{"v":{"title":"Slow ${i}"}}`, () => gate));
    await within(Promise.all(slow.map((one) => one.half)), "the forty didn't get half of what they send out");
    // All forty have said half of what they send, and hold their lines. Somebody else is served meanwhile, and sees nothing of them. (Each call gives up by itself
    // when no answer comes: the gate is still shut then, and the test is red, not waiting.)
    assert.equal(await books(), '{"v":["Kindred"]}');
    assert.equal((await call("calls/add", '{"v":{"title":"Quick"}}')).status, 200);
    open();
    const answers = await within(Promise.all(slow.map((one) => one.answer)), "the forty weren't all answered");
    assert.deepEqual(answers.map((a) => a?.status), Array(40).fill(200));
    assert.ok(answers.every((a) => a.text.includes('"k":["books"]')));
    const all = JSON.parse(await books()).v;
    assert.deepEqual(all.sort(), ["Kindred", "Quick", ...Array.from({ length: 40 }, (_, i) => `Slow ${i}`)].sort());
  } finally {
    open();
    for (const line of lines) line.destroy();
  }
});

test("one who goes in the middle of what they send has changed nothing, and holds nobody up", async () => {
  await forget();
  try {
    const gone = Array.from({ length: 10 }, (_, i) => slowly("calls/add", `{"v":{"title":"Gone ${i}"}}`, () => false));
    assert.deepEqual(await within(Promise.all(gone.map((one) => one.answer)), "the lines that were cut didn't close"), Array(10).fill(null));
    assert.equal((await call("calls/add", '{"v":{"title":"Emma"}}')).status, 200);
    assert.equal(await books(), '{"v":["Kindred","Emma"]}');
  } finally {
    for (const line of lines) line.destroy();
  }
});
