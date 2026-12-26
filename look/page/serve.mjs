// Serves this folder on this machine alone: `node serve.mjs`, then http://localhost:8080/?app (or ?plain, ?cube, ?box).
import http from "node:http";
import { readFile } from "node:fs/promises";

const KINDS = { html: "text/html", mjs: "text/javascript", wasm: "application/wasm" };
http.createServer(async (ask, answer) => {
  const name = new URL(ask.url, "http://localhost").pathname.slice(1) || "index.html";
  const kind = /^\w+\.(html|mjs|wasm)$/.exec(name)?.[1];
  const file = kind && (await readFile(new URL(name, import.meta.url)).catch(() => null));
  answer.writeHead(file ? 200 : 404, { "content-type": KINDS[kind] ?? "text/plain" }).end(file || "nothing here");
}).listen(8080, "127.0.0.1");
