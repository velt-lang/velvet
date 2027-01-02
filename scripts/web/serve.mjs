// web: serve.mjs <folder> <port> [--threads]: gives a folder's files to this machine alone, for looking at an app (scripts/web-app.sh) and for tests.
import { readFileSync } from "node:fs";
import { createServer } from "node:http";
import { extname, relative, resolve } from "node:path";
import { fileURLToPath } from "node:url";

const TYPES = { ".html": "text/html; charset=utf-8", ".mjs": "text/javascript", ".wasm": "application/wasm" };

const ALONE = { "cross-origin-opener-policy": "same-origin", "cross-origin-embedder-policy": "require-corp" };

/** `body`, or the piece of it that the header `Range` asks for; what such a server says of it. */
function pieceOf(body, range) {
  const [, from, to] = /^bytes=(\d+)-(\d+)$/.exec(range ?? "") ?? [];
  if (from === undefined) return { status: 200, body, headers: {} };
  if (Number(from) >= body.length) return { status: 416, body: Buffer.alloc(0), headers: { "content-range": `bytes */${body.length}` } };
  const end = Math.min(Number(to) + 1, body.length);
  return { status: 206, body: body.subarray(Number(from), end), headers: { "content-range": `bytes ${from}-${end - 1}/${body.length}` } };
}

/**
 * Resolves once it listens; `told(path)` hears of each file that isn't there. `odd(path, body, request, response)`, for tests: gives true when it
 * has answered by itself. `below`: the folder of the site that these files are for, as /hello/: nothing lies beside it, and an address in it that is
 * no file's gets index.html, as a server is asked to do for an app with pages of its own. `alone`: with the two headers that a browser asks for before it
 * lets workers share memory (threads); what such a page takes from another site has to allow it.
 */
export function serve(folder, port, told = () => {}, odd = () => false, below = "/", alone = false) {
  const base = resolve(folder);
  const server = createServer((request, response) => {
    let path = request.url;
    try {
      path = decodeURIComponent(new URL(request.url, "http://localhost").pathname);
      if (!path.startsWith(below)) throw new Error("beside");
      const inside = path.slice(below.length);
      const page = inside === "" || (below !== "/" && extname(inside) === "");
      const file = resolve(base, page ? "index.html" : `./${inside}`);
      if (relative(base, file).startsWith("..")) throw new Error("outside");
      const whole = readFileSync(file);
      if (odd(path, whole, request, response)) return;
      const { status, body, headers } = pieceOf(whole, request.headers.range);
      // Always the newest build.
      response.writeHead(status, { "content-type": TYPES[extname(file)] ?? "application/octet-stream", "cache-control": "no-store", "content-length": body.length, ...(alone ? ALONE : {}), ...headers });
      response.end(body);
    } catch {
      told(path);
      response.writeHead(404).end("not found");
    }
  });
  return new Promise((done, failed) => {
    server.on("error", failed);
    server.listen(port, "127.0.0.1", () => done(server));
  });
}

if (process.argv[1] && resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  const alone = process.argv.includes("--threads");
  const [folder, port = "8080"] = process.argv.slice(2).filter((a) => a !== "--threads");
  await serve(folder, Number(port), (path) => console.error(`not there: ${path}`), undefined, undefined, alone);
  console.log(`http://localhost:${port}/`);
}
