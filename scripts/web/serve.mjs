// web: serve.mjs <folder> <port>: gives a folder's files to this machine alone, for looking at an app (scripts/web-app.sh) and for tests.
import { readFileSync } from "node:fs";
import { createServer } from "node:http";
import { extname, relative, resolve } from "node:path";
import { fileURLToPath } from "node:url";

const TYPES = { ".html": "text/html; charset=utf-8", ".mjs": "text/javascript", ".wasm": "application/wasm" };

/** Resolves once it listens; `told(path)` hears of each file that isn't there. */
export function serve(folder, port, told = () => {}) {
  const base = resolve(folder);
  const server = createServer((request, response) => {
    let path = request.url;
    try {
      path = decodeURIComponent(new URL(request.url, "http://localhost").pathname);
      const file = resolve(base, path === "/" ? "index.html" : `.${path}`);
      if (relative(base, file).startsWith("..")) throw new Error("outside");
      const body = readFileSync(file);
      // Always the newest build.
      response.writeHead(200, { "content-type": TYPES[extname(file)] ?? "application/octet-stream", "cache-control": "no-store" });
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
  const [folder, port = "8080"] = process.argv.slice(2);
  await serve(folder, Number(port), (path) => console.error(`not there: ${path}`));
  console.log(`http://localhost:${port}/`);
}
