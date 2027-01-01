// common: talks to a server's program, which writes the common apps as HTML. It is told lines and answers with lines, both JSON, so that it needs no
// network:   {"do":"page","id":1,"app":"late"}   {"do":"answer","id":1,"key":"book-1","text":"…"}   {"do":"refuse", …}
// It says    {"id":1,"part":"<div id=\"app\">…"}  as often as it has something, {"id":1,"said":[…]} once the first part is out, {"id":1,"end":true}, and before
// that {"id":1,"failed":"…"} when the page could not be written.
// Its server functions, as a request for /rpc/… came:  {"do":"call","id":2,"url":"http://127.0.0.1:4000/rpc/calls/books","method":"POST","headers":[["origin","…"]],"text":"{}"}
// gets {"id":2,"status":200,"headers":[["x-velvet-rpc","1"]],"text":"{…}"}. Before them {"do":"known","text":"http://127.0.0.1:4000"} says by which address
// it is known outside, and {"do":"forget"} has it forget what the apps before left behind.

import { spawn } from "node:child_process";
import { createInterface } from "node:readline";

/** Starts `program`. */
export async function startServer(program) {
  const child = spawn(program, [], { stdio: ["pipe", "pipe", "inherit"] });
  const pages = new Map(), newest = new Map(), calls = new Map();
  let next = 0;
  createInterface({ input: child.stdout }).on("line", (line) => {
    if (!line.startsWith("{")) return console.error(`the server's program says: ${line}`);
    const { id, part, said, open, failed, end, status, headers, text } = JSON.parse(line), p = pages.get(id);
    if (status !== undefined) {
      calls.get(id)?.({ status, headers, text });
      return calls.delete(id);
    }
    if (p === undefined) return;
    if (failed !== undefined) p.write(`<div id="app">the server failed: ${failed.replace(/</g, "&lt;")}</div>`);
    if (part !== undefined) p.write(part);
    if (said !== undefined) p.said.push(...said);
    for (const key of open ?? []) p.open.add(key);
    if (end) {
      p.ended = true;
      p.done();
    }
  });
  // A program that ends, or never began, answers nobody: whoever waits is told at once, and whoever asks afterwards too.
  let ended = null;
  const GONE = { status: 502, headers: [["content-type", "text/plain"]], text: "the server's program has ended" };
  const tellAll = () => {
    for (const done of calls.values()) done(GONE);
    calls.clear();
    for (const p of pages.values()) if (!p.ended) {
      p.ended = true;
      p.write(`<div id="app">the server's program has ended: ${ended}</div>`);
      p.done();
    }
  };
  const end = (why) => {
    ended ??= why;
    tellAll();
  };
  child.once("error", (e) => end(e.message));
  child.once("exit", (code, signal) => end(signal ?? `it ended with ${code}`));
  child.stdin.on("error", () => {});
  const tell = (line) => { if (ended === null) child.stdin.write(`${JSON.stringify(line)}\n`); };
  return {
    /** Asks for the page of `app`: `write` gets its parts, `done` is called at its end. */
    page(app, write, done) {
      const id = ++next;
      pages.set(id, { write, done, said: [], open: new Set(), ended: false });
      newest.set(app, id);
      if (ended !== null) return tellAll();
      tell({ do: "page", id, app });
    },
    /** What the newest page of `app` said since it was asked last. */
    said: (app) => pages.get(newest.get(app))?.said.splice(0) ?? [],
    /** Whether that page still waits for this question, which is answered then. */
    answer(app, { verb, id: key, text }) {
      const id = newest.get(app), p = pages.get(id);
      if (p === undefined || p.ended || !p.open.delete(key)) return false;
      tell({ do: verb, id, key, text });
      return true;
    },
    /** By which address the server is known outside: what a browser says in `Origin`. */
    known: (origin) => tell({ do: "known", id: 0, text: origin }),
    /** Before an app begins where another has been. */
    forget: () => tell({ do: "forget", id: 0 }),
    /** A request for one of the server's functions; the answer's `status`, `headers` (pairs) and `text`. */
    call(url, method, headers, text) {
      const id = ++next;
      if (ended !== null) return Promise.resolve(GONE);
      return new Promise((done) => {
        calls.set(id, done);
        tell({ do: "call", id, url, method, headers, text });
      });
    },
    stop: () => child.kill(),
  };
}
