// web: a WebSocket of texts to a program on this machine (RFC 6455), as firefox.mjs needs one: the one that Node 22.24 brings is closed by Firefox after 4097 messages,
// and a run of our tests sends more.

import { randomBytes } from "node:crypto";
import { connect } from "node:net";

const [MORE, TEXT, CLOSE, PING, PONG] = [0, 1, 8, 9, 10];

/** Opens it. `heard(text)` for each message, `closed()` once when it is over. Gives { open, send(text), close() }. */
export async function openSocket(address, heard, closed) {
  const { hostname, port, pathname } = new URL(address), socket = connect(Number(port), hostname), it = { open: false };
  const frame = (kind, bytes) => {
    const mask = randomBytes(4), size = bytes.length;
    const head = Buffer.alloc(size < 126 ? 2 : size < 65536 ? 4 : 10);
    head[0] = 0x80 | kind;
    head[1] = 0x80 | (size < 126 ? size : size < 65536 ? 126 : 127);
    if (head.length === 4) head.writeUInt16BE(size, 2);
    if (head.length === 10) head.writeBigUInt64BE(BigInt(size), 2);
    socket.write(Buffer.concat([head, mask, bytes.map((byte, i) => byte ^ mask[i & 3])]));
  };
  let came = [], bytes = Buffer.alloc(0), ready = () => {}, failed = () => {};
  const take = () => {
    for (;;) {
      if (bytes.length < 2) return;
      const short = bytes[1] & 127, head = short < 126 ? 2 : short === 126 ? 4 : 10;
      if (bytes.length < head) return;
      const size = short < 126 ? short : short === 126 ? bytes.readUInt16BE(2) : Number(bytes.readBigUInt64BE(2));
      if (bytes.length < head + size) return;
      const last = (bytes[0] & 0x80) !== 0, kind = bytes[0] & 15, body = bytes.subarray(head, head + size);
      bytes = bytes.subarray(head + size);
      if (kind === PING) frame(PONG, body);
      else if (kind === CLOSE) return void socket.end();
      else if (kind === TEXT || kind === MORE) {
        came.push(body);
        if (!last) continue;
        const text = Buffer.concat(came).toString();
        came = [];
        heard(text);
      }
    }
  };
  socket.on("data", (some) => {
    bytes = Buffer.concat([bytes, some]);
    if (!it.open) {
      const end = bytes.indexOf("\r\n\r\n");
      if (end < 0) return;
      if (!/^HTTP\/1\.1 101 /.test(bytes.subarray(0, end).toString())) return void socket.destroy();
      bytes = bytes.subarray(end + 4);
      it.open = true;
      ready();
    }
    take();
  });
  socket.on("error", () => {});
  socket.on("close", () => {
    failed(new Error(`web-test: no socket at ${address}`));
    if (it.open) closed();
    it.open = false;
  });
  socket.write(`GET ${pathname} HTTP/1.1\r\nHost: ${hostname}:${port}\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: ${randomBytes(16).toString("base64")}\r\nSec-WebSocket-Version: 13\r\n\r\n`);
  await new Promise((resolve, reject) => { [ready, failed] = [resolve, reject]; });
  return Object.assign(it, { send: (text) => frame(TEXT, Buffer.from(text)), close: () => socket.destroy() });
}
