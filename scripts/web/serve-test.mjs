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
const ask = (headers) => new Promise((done, failed) => get({ port: server.address().port, path: "/a.wasm", headers }, (answer) => {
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

test("one that is older than the file is another build's: it is made anew", async () => {
  utimesSync(`${file}.br`, 1, 1);
  const { headers, body: got } = await ask({ "accept-encoding": "br" });
  assert.equal(headers["content-encoding"], "br");
  assert.ok(!got.equals(beside) && brotliDecompressSync(got).equals(body));
});
