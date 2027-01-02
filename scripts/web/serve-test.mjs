// web: serve.mjs: which form of a file it gives: what `velt pack web` laid beside it as `.br`, one that it makes itself, or the file as it is.
import assert from "node:assert/strict";
import { mkdtempSync, rmSync, utimesSync, writeFileSync } from "node:fs";
import { get } from "node:http";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { test } from "node:test";
import { brotliCompressSync, brotliDecompressSync, constants, gunzipSync } from "node:zlib";
import { serve } from "./serve.mjs";

const folder = mkdtempSync(join(tmpdir(), "serve-")), file = join(folder, "a.wasm");
const body = Buffer.from(Array.from({ length: 2000 }, (_, i) => `line ${(i * 7919) % 2003}`).join("\n"));
// (Another level than the server's own, so that one can tell who made it.)
const beside = brotliCompressSync(body, { params: { [constants.BROTLI_PARAM_QUALITY]: 0 } });
writeFileSync(file, body);
writeFileSync(`${file}.br`, beside);
const server = await serve(folder, 0);
const ask = (headers, path = "/a.wasm") => new Promise((done, failed) => get({ port: server.address().port, path, headers }, (answer) => {
  const pieces = [];
  answer.on("data", (one) => pieces.push(one)).on("end", () => done({ headers: answer.headers, body: Buffer.concat(pieces) }));
}).on("error", failed));
test.after(() => { server.close(); rmSync(folder, { recursive: true }); });

test("what lies beside a file is given to who takes brotli, as the file itself", async () => {
  const { headers, body: got } = await ask({ "accept-encoding": "gzip, br" });
  assert.deepEqual([headers["content-encoding"], headers["content-type"], headers.vary], ["br", "application/wasm", "accept-encoding"]);
  assert.ok(got.equals(beside));
});

test("who doesn't take it gets gzip, the file, or the piece asked for", async () => {
  const gzip = await ask({ "accept-encoding": "gzip" });
  assert.equal(gzip.headers["content-encoding"], "gzip");
  assert.ok(gunzipSync(gzip.body).equals(body));
  for (const headers of [{}, { "accept-encoding": "br;q=0" }]) assert.ok((await ask(headers)).body.equals(body));
  const piece = await ask({ "accept-encoding": "br", range: "bytes=2-5" });
  assert.ok(piece.headers["content-encoding"] === undefined && piece.body.equals(body.subarray(2, 6)));
});

test("what isn't the file made small is none of it, whatever its time: another build's, one cut off, one that unpacks without end", async () => {
  const others = { "another build's": brotliCompressSync(Buffer.from(body).fill("x", 0, 9)), "cut off": beside.subarray(0, -9), "no brotli": Buffer.from("no"), "too much": brotliCompressSync(Buffer.alloc(1e7)) };
  for (const [what, small] of Object.entries(others)) {
    // (Another file each time, as the server keeps what it gave for the same one.)
    const name = `${what.replaceAll(/\W/g, "-")}.wasm`;
    writeFileSync(join(folder, name), body);
    writeFileSync(join(folder, `${name}.br`), small);
    for (const at of [join(folder, name), join(folder, `${name}.br`)]) utimesSync(at, 1000, 1000);
    const { headers, body: got } = await ask({ "accept-encoding": "br" }, `/${name}`);
    assert.equal(headers["content-encoding"], "br", what);
    assert.ok(brotliDecompressSync(got).equals(body), what);
  }
});

test("a file that changed, at the same time by the clock, is given as it is now", async () => {
  const now = Buffer.from(body).fill("y", 0, 20);
  writeFileSync(file, now);
  for (const at of [file, `${file}.br`]) utimesSync(at, 1000, 1000);
  assert.ok(brotliDecompressSync((await ask({ "accept-encoding": "br" })).body).equals(now));
});
