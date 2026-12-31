// node trials/worker-page/serve.mjs [port] [address]: gives this folder with the two headers that let a page share memory with its workers. A browser takes them
// only over https or on localhost: put it behind whatever makes the https address.
import { createServer } from "node:http";
import { readFile } from "node:fs/promises";
import { extname, join } from "node:path";
import { fileURLToPath } from "node:url";

const [port = "8080", address = "127.0.0.1"] = process.argv.slice(2);
const TYPES = { ".html": "text/html; charset=utf-8", ".mjs": "text/javascript", ".wasm": "application/wasm" };
const FILES = ["index.html", "page.mjs", "draw.mjs", "worker.mjs", "velt_threads.mjs", "velt_web.mjs", "liquid.wasm"];
createServer(async (request, response) => {
  const name = new URL(request.url, "http://localhost").pathname.slice(1) || "index.html";
  if (!FILES.includes(name)) return void response.writeHead(404).end("not found");
  const body = await readFile(join(fileURLToPath(new URL(".", import.meta.url)), name));
  response.writeHead(200, {
    "content-type": TYPES[extname(name)], "content-length": body.length, "cache-control": "no-store",
    "cross-origin-opener-policy": "same-origin", "cross-origin-embedder-policy": "require-corp", "cross-origin-resource-policy": "same-origin",
  }).end(body);
}).listen(Number(port), address, () => console.log(`http://localhost:${port}/`));
