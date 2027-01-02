// A browser that opens its door and then answers nothing (scripts/web/self-test.sh): whoever tests with it has to give up in time.
// $SILENT_BROWSER_GOES=1: it goes at the first thing it is asked, as one that falls over.
import { createHash } from "node:crypto";
import { writeFileSync } from "node:fs";
import { createServer } from "node:http";
import { join } from "node:path";

const profile = process.argv.find((word) => word.startsWith("--user-data-dir=")).slice(16);
const server = createServer((_, response) => {
  response.end(JSON.stringify([{ type: "page", webSocketDebuggerUrl: `ws://127.0.0.1:${server.address().port}/page` }]));
});
server.on("upgrade", (request, socket) => {
  const key = createHash("sha1").update(`${request.headers["sec-websocket-key"]}258EAFA5-E914-47DA-95CA-C5AB0DC85B11`).digest("base64");
  socket.write(`HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: ${key}\r\n\r\n`);
  socket.on("error", () => {});
  if (process.env.SILENT_BROWSER_GOES === "1") socket.on("data", () => process.exit(0));
});
server.listen(0, "127.0.0.1", () => writeFileSync(join(profile, "DevToolsActivePort"), `${server.address().port}\n/page`));
