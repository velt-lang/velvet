// web: serve.mjs <folder> <port> [--threads]: gives a folder's files to this machine alone, for looking at an app (scripts/web-app.sh) and for tests.
import { readFileSync } from "node:fs";
import { createServer } from "node:http";
import { extname, relative, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { promisify } from "node:util";
import { brotliCompress, brotliDecompress, constants, gzip } from "node:zlib";

const TYPES = { ".html": "text/html; charset=utf-8", ".mjs": "text/javascript", ".wasm": "application/wasm" };

/** What gets smaller on its way: a program to a fifth, which counts for whoever looks at it from another machine. */
const SHRINKS = new Set([".html", ".mjs", ".wasm"]);
/** (At 4 a program of 15 MB takes a quarter of a second and is 3.0 MB; at 9 two seconds more make it 2.7.) */
const WAYS = {
  br: (body) => promisify(brotliCompress)(body, { params: { [constants.BROTLI_PARAM_QUALITY]: 4, [constants.BROTLI_PARAM_SIZE_HINT]: body.length } }),
  gzip: (body) => promisify(gzip)(body),
};
/** The last that was made of each file, by its way: a build takes the place of the one before. */
const made = new Map();

/** The way that the header `Accept-Encoding` likes best of those here, or undefined. */
function wayOf(accepts = "") {
  const likes = new Map(accepts.split(",").map((one) => one.trim().split(/\s*;\s*q=/)).map(([name, q = "1"]) => [name, Number(q)]));
  return Object.keys(WAYS).filter((way) => likes.get(way) > 0).sort((a, b) => likes.get(b) - likes.get(a))[0];
}

/** What `velt pack web` laid beside `file` (`.br`), if it is `body` made small: by what is in it, as a time says nothing. Else undefined. */
async function packed(file, body) {
  try {
    const small = readFileSync(`${file}.br`);
    return (await promisify(brotliDecompress)(small, { maxOutputLength: body.length + 1 })).equals(body) ? small : undefined;
  } catch {
    return undefined; // none there, or none that can be read
  }
}

/** `body`, which is what `file` has now, made smaller that way; undefined where that fails, and then it is tried again the next time. */
async function smaller(file, body, way) {
  const key = `${way} ${file}`;
  let have = made.get(key);
  if (!have?.of.equals(body)) made.set(key, (have = { of: body, body: way === "br" ? packed(file, body).then((small) => small ?? WAYS.br(body)) : WAYS[way](body) }));
  try {
    return await have.body;
  } catch {
    if (made.get(key) === have) made.delete(key);
    return undefined;
  }
}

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
  const server = createServer(async (request, response) => {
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
      // (A piece is of the file as it is, and only GET asks for one.)
      const range = request.method === "GET" ? request.headers.range : undefined;
      const way = range === undefined && SHRINKS.has(extname(file)) ? wayOf(request.headers["accept-encoding"]) : undefined;
      const small = way === undefined ? undefined : await smaller(file, whole, way);
      if (response.destroyed) return; // whoever asked has gone meanwhile
      const { status, body, headers } = small === undefined ? pieceOf(whole, range) : { status: 200, body: small, headers: { "content-encoding": way } };
      if (SHRINKS.has(extname(file))) headers.vary = "accept-encoding";
      // Always the newest build.
      response.writeHead(status, { "content-type": TYPES[extname(file)] ?? "application/octet-stream", "cache-control": "no-store", "content-length": body.length, ...(alone ? ALONE : {}), ...headers });
      response.end(body);
    } catch {
      if (response.headersSent) return void response.destroy();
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
